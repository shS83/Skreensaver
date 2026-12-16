#pragma once
#include <QOpenGLFunctions_3_3_Core>
#include <QOpenGLShaderProgram>
#include <QPainter>
#include <QPainterPath>
#include <QKeyEvent>
#include <utility>
#include <QStringList>
#include <QImage>
#include <QFont>
#include <QTextLayout>
#include <QRawFont>
#include <QVector>
#include <QVector2D>
#include <QVector3D>
#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <random>
#include <numeric>
#include <QRandomGenerator>
#include <vector>

class MorphogenesisScene : protected QOpenGLFunctions_3_3_Core {
    static constexpr int N=144000;
    static constexpr int SymbolCount=47;
    static constexpr float pi=3.14159265358979323846f;
    struct Point { QVector2D p,n; float edge; float clearance=1.f; };
    struct Vertex { float x,y,r,g,b,radius; };
    std::vector<Point> from_,to_;
    std::vector<QVector2D> start_,scatter_,blastVelocity_,veilEntry_,veilControl_;
    std::vector<Vertex> vertices_;
    std::array<std::vector<Vertex>,3> history_;
    static constexpr int ReactiveTrailCount=12;
    std::array<std::vector<Vertex>,ReactiveTrailCount> reactiveHistory_;
    std::vector<Vertex> reactiveCurrent_,reactiveGlow_;
    int reactiveHead_=0,reactiveCount_=0;
    float reactiveClock_=0;
    void clearReactiveHistory(){
        reactiveHead_=reactiveCount_=0;reactiveClock_=0;
        reactiveCurrent_.clear();reactiveGlow_.clear();
    }
    int regroupMode_=0;
    static constexpr int RegroupCount=4;
    std::array<int,RegroupCount> regroupBag_{{0,1,2,3}};
    int regroupCursor_=RegroupCount,lastRegroup_=-1;
    bool centerExplosionRequested_=false;
    static constexpr float BlastSeconds=2.25f;
    static constexpr float CenterReturnSeconds=1.65f;
    float transitionSeconds() const {
        return initial_?4.f:mode_==0?4.f:mode_==1?4.5f:
            regroupMode_==3?BlastSeconds+CenterReturnSeconds:6.f;
    }
    int historyHead_=0,historyCount_=0;
    float historyClock_=0;
    void clearHistory(){historyHead_=historyCount_=0;historyClock_=0;clearReactiveHistory();}
    std::unique_ptr<QOpenGLShaderProgram> program_;
    GLuint vao_=0,vbo_=0;
    std::mt19937 rng_{7231};
    // Independent symbol randomness: particle sampling does not control glyph order.
    std::mt19937 symbolRng_{QRandomGenerator::global()->generate()};
    std::array<int,SymbolCount> symbolBag_{};
    int symbolCursor_=SymbolCount;
    int drawSymbol(){
        if(symbolCursor_>=SymbolCount){
            std::iota(symbolBag_.begin(),symbolBag_.end(),0);
            std::shuffle(symbolBag_.begin(),symbolBag_.end(),symbolRng_);
            // Avoid repeating the last displayed symbol across bag boundaries.
            if(!initial_ && symbolBag_.front()==symbol_)
                std::swap(symbolBag_[0],symbolBag_[1]);
            symbolCursor_=0;
        }
        return symbolBag_[symbolCursor_++];
    }
    int symbol_=0,next_=0,mode_=0,forced_=-1;
    std::array<int,3> transitionBag_{{0,1,2}};
    int transitionCursor_=3,lastTransition_=-1;
    static constexpr int MaterialCount=12;
    int material_=0;
    float gradientAngle_=0.f;
    int gradientPalette_=0;
    float pixelScale_=1.f;
    QVector3D lightTint_{.1f,.45f,1.f};
    QVector3D audioTint_{.18f,.55f,1.f};
    int audioTintIndex_=-1;
    void chooseAudioTint(bool cycle=false){
        // Saturated independent colors for the reactive contour and its trail.
        static const std::array<QVector3D,12> colors{{
            {1.f,.08f,.22f},{1.f,.32f,.035f},{1.f,.85f,.035f},
            {.48f,1.f,.055f},{.035f,1.f,.32f},{.035f,1.f,.88f},
            {.035f,.55f,1.f},{.20f,.22f,1.f},{.58f,.12f,1.f},
            {.88f,.055f,1.f},{1.f,.055f,.55f},{.08f,.85f,1.f}
        }};
        const int count=int(colors.size());
        const int offset=std::uniform_int_distribution<int>(1,count-1)(symbolRng_);
        audioTintIndex_=audioTintIndex_<0
            ? std::uniform_int_distribution<int>(0,count-1)(symbolRng_)
            : (audioTintIndex_+(cycle?1:offset))%count;
        audioTint_=colors[audioTintIndex_];
    }
    QImage symbolMask_;
    GLuint reliefTexture_=0,materialVao_=0;
    bool reliefDirty_=true,materialFailed_=false;
    std::unique_ptr<QOpenGLShaderProgram> materialProgram_;
    int chooseTransition(){
        if(forced_>=0)return forced_;
        if(transitionCursor_>=3){
            std::shuffle(transitionBag_.begin(),transitionBag_.end(),rng_);
            if(transitionBag_[0]==lastTransition_)std::swap(transitionBag_[0],transitionBag_[1]);
            transitionCursor_=0;
        }
        return lastTransition_=transitionBag_[transitionCursor_++];
    }
    float t_=0,bass_=0,aspect_=1,clock_=0;
    QVector<float> waveform_;
    float displacement(const Point &q,int i) const {
        if(q.edge<=0.f)return 0.f;
        float phase=std::atan2(q.p.y(),q.p.x())/(2*pi)+.5f;
        float x=phase+clock_*.32f;x-=std::floor(x);
        float wave=0;
        if(waveform_.size()>1){float index=x*(waveform_.size()-1);int k=int(index);float f=index-k;wave=waveform_[k]*(1-f)+waveform_[std::min(k+1,int(waveform_.size())-1)]*f;}
        return std::min(q.clearance,q.edge*(bass_*.22f*(.85f+.15f*std::sin(phase*6*pi-clock_*5.f)) + .11f*std::abs(wave)));
    }
    bool initial_=true,failed_=false;
    float rand01(){return std::generate_canonical<float,24>(rng_);}
    static float ease(float x){x=std::clamp(x,0.f,1.f);return x*x*(3-2*x);}
    static QVector2D mix(QVector2D a,QVector2D b,float u){return a*(1-u)+b*u;}
    static QVector2D cubic(QVector2D a,QVector2D b,QVector2D c,QVector2D d,float t){float s=1-t;return a*(s*s*s)+b*(3*s*s*t)+c*(3*s*t*t)+d*(t*t*t);}
    static QVector3D color(int s,float u){
        const QVector3D palette[]={{.68f,.36f,1},{.25f,.76f,1},{1,.35f,.78f},{.23f,1,.95f},{1,.75f,.30f},{.52f,.95f,.37f},{.91f,.52f,1},{1,.43f,.32f}};
        return palette[s%8]*(1-u)+palette[(s+1)%8]*u;
    }
    std::vector<Point> shape(int index){
        QImage im(512,512,QImage::Format_RGB32);im.fill(Qt::black);
        QPainter p(&im);p.setRenderHint(QPainter::Antialiasing);p.setPen(Qt::white);
        QFont f("DejaVu Sans");f.setPixelSize(390);f.setBold(true);p.setFont(f);
        const QStringList glyphs={QString::fromUtf8("γ"),QString::fromUtf8("∞"),QString::fromUtf8("Ω"),QString::fromUtf8("Φ"),QString::fromUtf8("♡"),QString::fromUtf8("⯗"),QString::fromUtf8("⦕"),QString::fromUtf8("⦖"),QString::fromUtf8("〶"),QString::fromUtf8("⦉"),QString::fromUtf8("⥊"),QString::fromUtf8("ꚼ"),QString::fromUtf8("🜲"),QString::fromUtf8("🝪"),QString::fromUtf8("🝜"),QString::fromUtf8("Ɣ"),QString::fromUtf8("☯"),QString::fromUtf8("⚛"),QString::fromUtf8("☀"),QString::fromUtf8("ɀ"),QString::fromUtf8("Ꝑ"),QString::fromUtf8("Ⱥ"),QString::fromUtf8("Ꝝ"),QString::fromUtf8("ꌚ"),QString::fromUtf8("ῼ"),QString::fromUtf8("᚛"),QString::fromUtf8("࿐"),QString::fromUtf8("ꗟ"),QString::fromUtf8("㊷"),QString::fromUtf8("ꌗ"),QString::fromUtf8("Ꭶ"),QString::fromUtf8("≫"),QString::fromUtf8("⟑"),QString::fromUtf8("⫸"),QString::fromUtf8(""),QString::fromUtf8("⦅"),QString::fromUtf8("⦆"),QString::fromUtf8("⦓"),QString::fromUtf8("⦔"),QString::fromUtf8("⧐"),QString::fromUtf8("⧌"),QString::fromUtf8("⦨"),QString::fromUtf8("🝧")};
        if(index<5 || (index>=9 && index<SymbolCount)){
            const QString glyph=glyphs[index<5?index:index-4];
            QPainterPath path;
            // Resolve actual glyph runs including Qt's font fallback; reject missing glyphs.
            const QStringList families={QStringLiteral("DejaVu Sans"),QStringLiteral("Noto Sans Symbols 2"),QStringLiteral("Noto Sans Symbols"),QStringLiteral("Symbola"),QStringLiteral("Symbols Nerd Font Mono"),QStringLiteral("JetBrainsMono Nerd Font")};
            for(const QString &family:families){
                QFont candidate(f);candidate.setFamily(family);
                QTextLayout layout(glyph,candidate);
                layout.beginLayout();auto line=layout.createLine();if(line.isValid())line.setLineWidth(1000);layout.endLayout();
                QPainterPath trial;bool valid=true;
                for(const auto &run:layout.glyphRuns()){
                    auto ids=run.glyphIndexes();auto positions=run.positions();auto raw=run.rawFont();
                    for(qsizetype j=0;j<ids.size();++j){
                        if(ids[j]==0 || j>=positions.size()){valid=false;break;}
                        auto outline=raw.pathForGlyph(ids[j]);outline.translate(positions[j]);trial.addPath(outline);
                    }
                    if(!valid)break;
                }
                if(valid&&!trial.isEmpty()){path=trial;break;}
            }
            if(path.isEmpty()){
                // Apple private-use symbol has no guaranteed font; use a vector fallback.
                if(glyph==QString::fromUtf8("")){
                    path.moveTo(0,-45);path.cubicTo(-70,-95,-135,-20,-110,65);
                    path.cubicTo(-90,145,-45,180,0,145);path.cubicTo(45,180,90,145,110,65);
                    path.cubicTo(135,-20,70,-95,0,-45);path.closeSubpath();
                    path.moveTo(0,-55);path.cubicTo(-8,-105,35,-140,75,-140);
                    path.cubicTo(72,-90,35,-60,0,-55);path.closeSubpath();
                }else{
                    p.end();
                    return {};
                }
            }
            const QRectF b=path.boundingRect();
            if(b.width()>0&&b.height()>0){
                p.translate(256,256);p.scale(365/std::max(b.width(),b.height()),365/std::max(b.width(),b.height()));
                p.translate(-b.center());p.fillPath(path,Qt::white);
            }
        }else if(index==8){
            // Arch-inspired silhouette, independent of installed Nerd Fonts.
            QPainterPath arch;
            arch.moveTo(256,65);arch.cubicTo(216,166,154,298,78,447);
            arch.cubicTo(127,418,174,395,217,388);
            arch.cubicTo(202,317,222,279,256,279);
            arch.cubicTo(290,279,310,317,295,388);
            arch.cubicTo(338,395,385,418,434,447);
            arch.cubicTo(358,298,296,166,256,65);arch.closeSubpath();
            p.fillPath(arch,Qt::white);
        }else{
            p.setPen(QPen(Qt::white,15,Qt::SolidLine,Qt::RoundCap));
            if(index==5){for(int i=0;i<6;++i){float a=i*pi/3;p.drawEllipse(QPointF(256+87*std::cos(a),256+87*std::sin(a)),87,87);}p.drawEllipse(QPointF(256,256),87,87);}
            else if(index==6){QPainterPath path;for(int i=0;i<1000;++i){float a=i*.018f,r=8+i*.17f;QPointF q(256+r*std::cos(a),256+r*std::sin(a));if(i==0)path.moveTo(q);else path.lineTo(q);}p.drawPath(path);}
            else {p.drawEllipse(QPointF(256,256),160,160);p.drawLine(96,256,416,256);p.drawLine(256,96,256,416);}
        }
        p.end();
        symbolMask_=im;reliefDirty_=true;
        std::vector<Point> pixels;
        auto at=[&](int x,int y){return float(qRed(im.pixel(x,y)))/255.f;};
        for(int y=3;y<509;++y)for(int x=3;x<509;++x)if(at(x,y)>.5f){
            QVector2D n(at(x-3,y)-at(x+3,y),at(x,y+3)-at(x,y-3));
            float edge=std::min(1.f,n.length());if(edge>0)n.normalize();
            float clearance=1.f;
            if(edge>0){
                // Probe outward until the opposite stroke is encountered; both sides
                // receive at most half the free gap, minus sprite clearance.
                bool outside=false;int exitStep=0;
                for(int s=1;s<=180;++s){
                    int xx=qRound(x+n.x()*s),yy=qRound(y-n.y()*s);
                    if(xx<0||xx>=512||yy<0||yy>=512)break;
                    bool solid=at(xx,yy)>.5f;
                    if(!solid&&!outside){outside=true;exitStep=s;}
                    else if(solid&&outside){
                        clearance=std::max(0.f,(exitStep+(s-exitStep)*.5f-3.f)/256.f);break;
                    }
                }
                // Also cap diagonal normals against nearby opposing boundaries.
                if(!outside)clearance=0.f;
            }
            pixels.push_back({QVector2D((x-256)/256.f,(256-y)/256.f),n,edge,clearance});
        }
        if(pixels.empty())return {};
        std::vector<Point> result;result.reserve(N);
        for(int i=0;i<N;++i){
            auto q=pixels[std::min(pixels.size()-1,size_t(rand01()*pixels.size()))];
            q.p+=QVector2D(rand01()-.5f,rand01()-.5f)/256.f;result.push_back(q);
        }
        std::sort(result.begin(),result.end(),[](const Point&a,const Point&b){
            int ax=int((a.p.x()+1)*32),bx=int((b.p.x()+1)*32);
            return ax==bx?a.p.y()<b.p.y():ax<bx;
        });
        return result;
    }
    QVector2D outside(int i,float a)const{
        float side=float(i%4),lane=std::sin(i*.017f)*.8f;
        float x=std::max(1.f,a),y=std::max(1.f,1/a);
        if(side==0)return {-x-1.0f,lane*y};
        if(side==1)return {x+1.0f,lane*y};
        if(side==2)return {lane*x,y+1.0f};
        return {lane*x,-y-1.0f};
    }
    void prepare(int mode,bool forceCenter=false){
        mode_=mode;t_=0;
        if(mode==2&&!initial_){
            if(regroupCursor_>=RegroupCount){
                std::shuffle(regroupBag_.begin(),regroupBag_.end(),symbolRng_);
                if(regroupBag_.front()==lastRegroup_)
                    std::swap(regroupBag_[0],regroupBag_[1]);
                regroupCursor_=0;
            }
            if(forceCenter) {
                regroupMode_=lastRegroup_=3;
            }else{
                regroupMode_=lastRegroup_=regroupBag_[regroupCursor_++];
            }
        }
        chooseAudioTint();
        material_=int(rand01()*MaterialCount);
        gradientAngle_=rand01()*2*pi;
        gradientPalette_=int(rand01()*12);
        const QVector3D lights[]={{.06f,.38f,1.f},{.95f,.06f,.55f},{.08f,1.f,.72f},{1.f,.35f,.04f},{.58f,.13f,1.f}};
        lightTint_=lights[int(rand01()*5)];
        to_.clear();
        // Skip unavailable glyphs without biasing the selection toward adjacent indices.
        for(int tries=0;to_.empty()&&tries<2*SymbolCount;++tries){
            next_=drawSymbol();
            if(!initial_ && next_==symbol_)continue;
            to_=shape(next_);
        }
        if(to_.empty()){next_=(!initial_&&symbol_==8)?5:8;to_=shape(next_);}
        if(initial_){from_=to_;symbol_=next_;}
        start_.resize(N);scatter_.resize(N);blastVelocity_.resize(N);veilEntry_.resize(N);veilControl_.resize(N);
        const float xl=std::max(1.f,aspect_),yl=std::max(1.f,1.f/aspect_);
        const std::array<QVector2D,8> sources{{{-xl*.82f,yl+.25f},{-xl*.42f,yl+.25f},{0,yl+.25f},{xl*.42f,yl+.25f},{xl*.82f,yl+.25f},{-xl-.25f,yl*.45f},{xl+.25f,yl*.45f},{0,-yl-.25f}}};
        for(int i=0;i<N;++i){
            start_[i]=initial_?outside(i,aspect_):from_[i].p+from_[i].n*displacement(from_[i],i);
            float a=rand01()*2*pi;
            QVector2D d(std::cos(a),std::sin(a));
            if(mode==2&&!initial_){
                d=from_[i].p.normalized()+d*.35f;if(d.lengthSquared()<.001f)d=QVector2D(1,0);d.normalize();
                // Wide random speed distribution; slow particles fade in place.

                const float speed=.035f+6.2f*std::pow(rand01(),2.1f);
                blastVelocity_[i]=d*speed;
                scatter_[i]=start_[i]+blastVelocity_[i]*2.25f;
                int source=i%8;
                float jitter=(rand01()-.5f)*.055f;
                QVector2D entry=sources[source];
                if(source<=4||source==7)entry.setX(entry.x()+jitter);
                else entry.setY(entry.y()+jitter);
                veilEntry_[i]=entry;
                QVector2D control=entry;
                if(source<=4)control.setY(entry.y()-.72f*yl);
                else if(source==5)control+=QVector2D(.48f*xl,-.24f*yl);
                else if(source==6)control+=QVector2D(-.48f*xl,-.24f*yl);
                else control.setY(entry.y()+.65f*yl);
                veilControl_[i]=control;
                if(regroupMode_==3){
                    veilEntry_[i]=QVector2D();
                    veilControl_[i]=QVector2D();
                }else if(regroupMode_!=0){
                    // Visible particles re-form near their own scattered location.
                    QVector2D local(std::clamp(scatter_[i].x(),-xl*.94f,xl*.94f),std::clamp(scatter_[i].y(),-yl*.94f,yl*.94f));
                    if(regroupMode_==1){
                        float gx=xl*.32f,gy=yl*.32f;
                        local=QVector2D(std::round(local.x()/gx)*gx,std::round(local.y()/gy)*gy)+QVector2D((rand01()-.5f)*.16f,(rand01()-.5f)*.16f);
                    }else{
                        float gy=yl*.25f;
                        local.setY(std::round(local.y()/gy)*gy+(rand01()-.5f)*.028f);
                    }
                    veilEntry_[i]=local;veilControl_[i]=mix(local,to_[i].p,.3f);
                }
            }else scatter_[i]=d*(.45f+.35f*rand01());
        }
    }
    bool initMaterial(){
        if(materialProgram_)return true;
        if(materialFailed_)return false;
        auto p=std::make_unique<QOpenGLShaderProgram>();
        const char* vs=R"GL(#version 330 core
uniform vec2 scale;
out vec2 uv;
void main(){
    vec2 corners[4]=vec2[4](vec2(-1,-1),vec2(1,-1),vec2(-1,1),vec2(1,1));
    vec2 q=corners[gl_VertexID];uv=q*.5+.5;
    gl_Position=vec4(q*scale,0,1);
}
)GL";
        const char* fs=R"GL(#version 330 core
in vec2 uv;
out vec4 frag;
uniform sampler2D relief;
uniform int material;
uniform float time;
uniform float amount;
uniform vec3 tint;
uniform float gradientAngle;
uniform vec3 gradientA;
uniform vec3 gradientB;
uniform vec3 gradientC;
float hash(vec2 p){return fract(sin(dot(p,vec2(127.1,311.7)))*43758.5453);}
float noise(vec2 p){vec2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);return mix(mix(hash(i),hash(i+vec2(1,0)),f.x),mix(hash(i+vec2(0,1)),hash(i+1.),f.x),f.y);}
uniform vec3 lightTint;
uniform float pixelsPerTexel;
vec3 ramp(float t){
    t=clamp(t,0.,1.);
    return t<.5?mix(gradientA,gradientB,smoothstep(0.,.5,t))
                 :mix(gradientB,gradientC,smoothstep(.5,1.,t));
}
void main(){
    vec2 p=uv-.5;
    vec2 axis=vec2(cos(gradientAngle),sin(gradientAngle));
    vec4 m=texture(relief,uv);
    float mask=m.r;
    float distancePx=m.g*pixelsPerTexel;
    float outline=0.;
    if(max(mask,outline)<.01)discard;
    vec3 col;
    if(material==0 || material==1 || material==2){
        float t=material==0?dot(p,axis)*1.45+.5:material==1?length(p)*2.6:fract((atan(p.y,p.x)-gradientAngle)/6.28318530718+1.);
        if(material==2){
            float f=t*3.;
            col=f<1.?mix(gradientA,gradientB,smoothstep(0.,1.,f)):
                f<2.?mix(gradientB,gradientC,smoothstep(0.,1.,f-1.)):
                      mix(gradientC,gradientA,smoothstep(0.,1.,f-2.));
        }else col=ramp(t);
    }else if(material==3 || material==4 || material>=8){
        // Traveling luminous filaments, not a uniform white flash.
        float flow=noise(uv*12.+vec2(time*.23,-time*.18));
        float w=sin(uv.y*42.+flow*8.-time*2.);
        if(material==4)w=sin(uv.x*32.+uv.y*11.+sin(uv.y*14.+time)*2.-time*2.7);
        float core=pow(.5+.5*w,12.);
        float halo=pow(.5+.5*w,3.);
        vec3 lamp=material==4?vec3(.035,.30,1.):lightTint;
        if(material==3 || material==4){
            col=ramp(dot(p,axis)*1.45+.5)*.24+lamp*(halo*.70+core*.85)+vec3(.65,.82,1.)*core*.32;
        }else{
            // Four distinct filament fields, each with a colored halo and bright core.
            float phase=0.;
            if(material==8){
                lamp=vec3(1.,.84,.025);
                phase=uv.y*49.+sin(uv.x*13.+time*.8)*2.8-time*2.9;
            }else if(material==9){
                lamp=vec3(1.,.035,.055);
                phase=uv.x*38.+uv.y*22.+flow*6.-time*2.2;
            }else if(material==10){
                lamp=vec3(.46,1.,.025);
                phase=length(p+vec2(.18*sin(time*.45),.12*cos(time*.38)))*57.+flow*3.-time*3.1;
            }else{
                phase=uv.y*41.+sin(uv.x*15.-time*.7)*3.+flow*4.-time*2.5;
                float hue=uv.x*.62+uv.y*.37+time*.075;
                lamp=.5+.5*cos(6.2831853*(hue+vec3(0.,-.333333,.333333)));
                lamp=pow(lamp,vec3(.65));
            }
            float wave=.5+.5*sin(phase);
            core=pow(wave,15.);
            halo=pow(wave,3.8);
            vec3 hot=mix(lamp,vec3(1.),.38);
            col=lamp*(.055+.76*halo)+hot*core*.88;
        }
    }else if(material==5){
        // Fresh painted plaster: small, nearly uniform granular stipple, no terrain.
        vec2 q=uv*512.;
        float grain=noise(q*1.35);
        float fine=hash(floor(q*2.));
        float pit=smoothstep(.68,.95,grain);
        col=ramp(1.-uv.y)*(.94+.09*(fine-.5)-.12*pit)+vec3(.025)*(1.-pit);
    }else if(material==6){
        // Fine diagonal textile weave with a restrained two-tone sheen.
        vec2 q=uv*512.;
        float weave=sin(q.x*1.8)*sin(q.y*1.8);
        col=ramp(dot(p,axis)*1.45+.5)*(.91+.09*weave);
    }else{
        // Smooth two-axis color field, no moving lighting.
        col=mix(ramp(uv.x),gradientC,smoothstep(.15,.95,uv.y)*.65);
    }
    frag=vec4(clamp(col,0.,1.),max(mask,outline)*amount);
}
)GL";
        if(!p->addShaderFromSourceCode(QOpenGLShader::Vertex,vs)||
           !p->addShaderFromSourceCode(QOpenGLShader::Fragment,fs)||!p->link()){materialFailed_=true;return false;}
        materialProgram_=std::move(p);
        glGenVertexArrays(1,&materialVao_);
        glGenTextures(1,&reliefTexture_);
        return true;
    }
    void uploadRelief(){
        if(!reliefDirty_||symbolMask_.isNull())return;
        constexpr int S=512;
        // Distance outside the silhouette, used only for the flat double outline.
        std::vector<float> d(S*S);
        for(int y=0;y<S;++y)for(int x=0;x<S;++x)
            d[y*S+x]=qRed(symbolMask_.pixel(x,y))>127?0.f:1000.f;
        constexpr float diagonal=1.41421356f;
        for(int y=1;y<S-1;++y)for(int x=1;x<S-1;++x){
            int i=y*S+x;
            d[i]=std::min({d[i],d[i-1]+1,d[i-S]+1,d[i-S-1]+diagonal,d[i-S+1]+diagonal});
        }
        for(int y=S-2;y>0;--y)for(int x=S-2;x>0;--x){
            int i=y*S+x;
            d[i]=std::min({d[i],d[i+1]+1,d[i+S]+1,d[i+S+1]+diagonal,d[i+S-1]+diagonal});
        }
        std::vector<float> packed(S*S*2);
        for(int y=0;y<S;++y)for(int x=0;x<S;++x){
            int i=((S-1-y)*S+x)*2;
            packed[i]=qRed(symbolMask_.pixel(x,y))/255.f;
            packed[i+1]=d[y*S+x];
        }
        glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,reliefTexture_);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RG32F,S,S,0,GL_RG,GL_FLOAT,packed.data());
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        glBindTexture(GL_TEXTURE_2D,0);reliefDirty_=false;
    }
    void drawMaterial(float amount){
        if(amount<=.001f||!initMaterial())return;
        uploadRelief();
        glEnable(GL_BLEND);glBlendEquation(GL_FUNC_ADD);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        materialProgram_->bind();
        materialProgram_->setUniformValue("scale",QVector2D(std::min(1.f,1/aspect_),std::min(1.f,aspect_)));
        materialProgram_->setUniformValue("relief",0);
        materialProgram_->setUniformValue("material",material_);
        materialProgram_->setUniformValue("time",clock_);
        materialProgram_->setUniformValue("amount",amount);
        materialProgram_->setUniformValue("tint",color(next_,.5f));
        materialProgram_->setUniformValue("gradientAngle",gradientAngle_);
        const QVector3D palettes[12][3]={
            {{.07f,.02f,.35f},{.72f,.06f,.96f},{.04f,.94f,1.f}},
            {{.02f,.16f,.12f},{.12f,.98f,.54f},{.97f,1.f,.12f}},
            {{.42f,.02f,.16f},{1.f,.13f,.26f},{1.f,.74f,.06f}},
            {{.04f,.10f,.55f},{.10f,.62f,1.f},{1.f,.34f,.78f}},
            {{.25f,.03f,.42f},{1.f,.36f,.08f},{1.f,.94f,.38f}},
            {{.04f,.32f,.45f},{.1f,1.f,.88f},{.93f,.25f,.63f}},
            {{.12f,.08f,.28f},{.73f,.52f,1.f},{.92f,.99f,1.f}},
            {{.40f,.02f,.04f},{1.f,.20f,.10f},{.12f,.68f,1.f}},
            {{.02f,.03f,.09f},{.13f,.29f,.95f},{.80f,1.f,.05f}},
            {{.21f,.05f,.35f},{.95f,.13f,.55f},{.12f,1.f,.43f}},
            {{.08f,.12f,.23f},{.30f,.64f,.65f},{.98f,.72f,.50f}},
            {{.09f,.02f,.18f},{.95f,.87f,.93f},{.35f,.16f,.83f}}
        };
        materialProgram_->setUniformValue("gradientA",palettes[gradientPalette_][0]);
        materialProgram_->setUniformValue("gradientB",palettes[gradientPalette_][1]);
        materialProgram_->setUniformValue("gradientC",palettes[gradientPalette_][2]);
        materialProgram_->setUniformValue("lightTint",lightTint_);
        materialProgram_->setUniformValue("pixelsPerTexel",pixelScale_);
        glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,reliefTexture_);
        glBindVertexArray(materialVao_);glDrawArrays(GL_TRIANGLE_STRIP,0,4);
        glBindVertexArray(0);glBindTexture(GL_TEXTURE_2D,0);materialProgram_->release();
        glDisable(GL_BLEND);
    }
    bool init(){
        if(vao_)return true;
        if(!initializeOpenGLFunctions())return false;
        program_=std::make_unique<QOpenGLShaderProgram>();
        const char* vs=R"GL(#version 330 core
layout(location=0) in vec2 pos;
layout(location=1) in vec3 rgb;
uniform vec2 scale;
layout(location=2) in float radius;
uniform float spread;
out vec3 c;
void main(){gl_Position=vec4(pos*scale,0,1);gl_PointSize=2.0*radius*spread;c=rgb;}
)GL";
        const char* fs=R"GL(#version 330 core
in vec3 c;
uniform float gain;
uniform int glow;
uniform int reactivePass;
out vec4 frag;
void main(){float r=length(gl_PointCoord*2.0-1.0);if(r>=1.0)discard;
float a=glow==1 ? exp(-r*r*4.5)*(1.0-smoothstep(.65,1.0,r)) : 1.0-smoothstep(.52,1.0,r);
float opacity=a*gain;
// Reactive RGB is premultiplied by its activity; use matching alpha to
// retain hue even when thousands of overlapping particles share a pixel.
float alpha=reactivePass==1?opacity*max(c.r,max(c.g,c.b)):opacity;
frag=vec4(c*opacity,alpha);}
)GL";
        if(!program_->addShaderFromSourceCode(QOpenGLShader::Vertex,vs)||!program_->addShaderFromSourceCode(QOpenGLShader::Fragment,fs)||!program_->link())return false;
        glGenVertexArrays(1,&vao_);glGenBuffers(1,&vbo_);
        glBindVertexArray(vao_);glBindBuffer(GL_ARRAY_BUFFER,vbo_);
        glBufferData(GL_ARRAY_BUFFER,N*sizeof(Vertex),nullptr,GL_STREAM_DRAW);
        glEnableVertexAttribArray(0);glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,sizeof(Vertex),nullptr);
        glEnableVertexAttribArray(1);glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),reinterpret_cast<void*>(2*sizeof(float)));
        glEnableVertexAttribArray(2);glVertexAttribPointer(2,1,GL_FLOAT,GL_FALSE,sizeof(Vertex),reinterpret_cast<void*>(5*sizeof(float)));
        glBindVertexArray(0);return true;
    }
public:
    void setWaveform(const QVector<float>& samples){waveform_=samples;}
    bool paint(float dt,int w,int h,GLuint target,float energy,float mid,float treble,float pulse){
        if(failed_)return false;
        if(!init()){failed_=true;return false;}
        const float newAspect=float(w)/std::max(1,h);
        if(std::abs(newAspect-aspect_)>.01f)clearHistory();
        aspect_=newAspect;
        pixelScale_=float(std::min(w,h))/512.f;
        dt=std::clamp(dt,0.f,.1f);
        clock_+=dt;
        float input=std::clamp(energy*.05f+pulse*1.25f,0.f,1.f);
        bass_+=(input-bass_)*(1-std::exp(-dt/(input>bass_?.006f:.10f)));
        if(to_.empty())prepare(2);
        t_+=dt;
        float transition=transitionSeconds();
        const bool forceCenter=centerExplosionRequested_ && t_>=transition;
        if(forceCenter || t_>=transition+8.f){
            centerExplosionRequested_=false;
            clearHistory();
            from_=std::move(to_);symbol_=next_;initial_=false;
            prepare(forceCenter?2:chooseTransition(),forceCenter);
            transition=transitionSeconds();
        }
        vertices_.resize(N);
        float progress=std::clamp(t_/transition,0.f,1.f);
        const float blastEnd=BlastSeconds/transition;
        float formed=t_-transition;
        float white=ease(formed/.25f)*(1.f-ease((formed-.25f)/.65f));
        float surface=ease((formed-.20f)/.85f)*(1.f-ease((formed-7.15f)/.85f));
        if(surface>0.f && !initMaterial())surface=0.f;
        reactiveCurrent_.clear();
        reactiveGlow_.clear();
        if(progress<1.f)clearReactiveHistory();
        for(int i=0;i<N;++i){
            float lane=float(i%113)/112.f;
            float u=ease((progress-.17f*lane)/(.83f));
            const auto &q=to_[i];
            const float audioOffset=displacement(q,i);
            QVector2D dest=q.p+q.n*audioOffset;
            QVector2D pos;
            float centerReveal=1.f;
            if(initial_){pos=mix(start_[i],dest,u);pos+=QVector2D(std::sin(lane*8+u*6),std::cos(lane*8+u*6))*(.28f*std::sin(pi*u));}
            else if(mode_==0){pos=mix(start_[i],dest,u);pos+=QVector2D(std::sin(i*.013f),std::cos(i*.013f))*(.12f*std::sin(pi*u));}
            else if(mode_==1){
                if(progress<.38f)pos=mix(start_[i],scatter_[i],ease(progress/.38f));
                else pos=mix(scatter_[i],dest,ease((progress-.38f)/.62f));
            }else{
                if(progress<blastEnd){
                    // Preserve the original explosion duration and velocity.
                    pos=start_[i]+blastVelocity_[i]*(progress/blastEnd*BlastSeconds);
                }else{
                    float v=std::clamp(((progress-blastEnd)/(1.f-blastEnd)-.20f*lane)/.80f,0.f,1.f);
                    QVector2D entry=veilEntry_[i],control=veilControl_[i];
                    if(regroupMode_==3){
                        // Continuous emission: independently stagger every particle,
                        // fly rapidly to its full-size target, then stay there.
                        unsigned h=unsigned(i)*2654435761u;
                        h^=h>>16;h*=2246822519u;h^=h>>13;
                        const float emission=float(h&0xffffu)/65535.f;
                        const float delay=emission*1.35f;
                        const float distance=dest.length();
                        const float travel=.07f+std::min(.21f,distance*.25f);
                        const float age=t_-BlastSeconds-delay;
                        const float radial=std::clamp(age/travel,0.f,1.f);
                        // Near-linear flight with a short deceleration at arrival.
                        const float arrival=radial<.8f?radial:
                            1.f-.2f*std::pow((1.f-radial)/.2f,2.f);
                        pos=dest*arrival;
                        // Unborn particles are invisible; arriving ones remain visible.
                        centerReveal=ease(age/.025f);
                    }else if(regroupMode_==0){
                        float stream=v*v*(2.f-v);
                        QVector2D funnel=cubic(entry,control,control*.40f,QVector2D(),std::min(1.f,stream*1.4f));
                        pos=mix(funnel,dest,ease((v-.35f)/.65f));
                    }else{
                        pos=cubic(entry,control,mix(entry,dest,.65f),dest,ease(v));
                    }
                }
            }
            float hue=.5f+.5f*std::sin(q.p.x()*3+q.p.y()*2);
            const auto &old=from_[i].p;
            float oldHue=.5f+.5f*std::sin(old.x()*3+old.y()*2);
            QVector3D c=color(symbol_,oldHue)*(1-u)+color(next_,hue)*u;
            if(!initial_&&mode_==2){
                const float blastPhase=progress/blastEnd;
                const float fadeStart=.32f+(.10f/.375f)*lane;
                float oldVis=1.f-ease((blastPhase-fadeStart)/(1.f-fadeStart));
                float newVis=regroupMode_==3
                    ? (progress>=blastEnd?centerReveal:0.f)
                    : ease((progress-blastEnd-.125f*lane)/.16f);
                c=color(symbol_,oldHue)*oldVis+color(next_,hue)*newVis;
            }
            // Keep flying particles bright while retaining color in the dense symbol.
            float flight=std::min(ease(progress/.10f),1.f-ease((progress-.78f)/.22f));
            if(initial_)flight=1.f-ease((progress-.78f)/.22f);
            unsigned hash=unsigned(i)*2654435761u;hash^=hash>>16;
            float selector=float(hash%1000u)/1000.f;
            float radius=selector<.70f?1.f:selector<.90f?2.f:selector<.97f?3.f:selector<.99f?4.f:5.f;
            float gain=(.14f+.74f*flight+.10f*bass_+.05f*treble)/std::sqrt(radius);
            c=c*(1-white)+QVector3D(1,1,1)*white;
            // Interior particles reveal the relief; audio-reactive edge particles stay luminous.
            // Solid material replaces static particles; audio contours are separate.
            gain*=1.f-surface;
            if(surface>0.f){
                // Keep the existing reactive positions; emphasize only their edge color.
                float stroke=surface*q.edge;
                QVector3D rim=material_==4?QVector3D(.08f,.45f,1.f):material_==3?lightTint_:color(gradientPalette_+3,.5f)*.65f+QVector3D(.35f,.35f,.35f);
                if(material_==8)rim=QVector3D(1.f,.84f,.10f);
                else if(material_==9)rim=QVector3D(1.f,.10f,.15f);
                else if(material_==10)rim=QVector3D(.53f,1.f,.08f);
                else if(material_==11){
                    float phase=2*pi*(q.p.x()*.31f+q.p.y()*.185f+clock_*.075f+.495f);
                    rim=QVector3D(.5f+.5f*std::cos(phase),.5f+.5f*std::cos(phase-2*pi/3),.5f+.5f*std::cos(phase+2*pi/3));
                }
                c=c*(1.f-stroke*.8f)+rim*(stroke*.8f);
                gain*=1.f+stroke*.65f;

            }
            const QVector3D contourColor=audioTint_;
            c*=gain;
            vertices_[i]={pos.x(),pos.y(),c.x(),c.y(),c.z(),radius};
            const float active=progress>=1.f
                ? ease((audioOffset-.004f)/.020f)*ease((q.edge-.18f)/.55f)*surface : 0.f;
            if(active>.01f && i%3==0){
                const QVector3D glowColor=contourColor*(.38f*active);
                const float coreRadius=std::min(2.6f,1.35f+radius*.30f);
                reactiveGlow_.push_back({pos.x(),pos.y(),glowColor.x(),glowColor.y(),glowColor.z(),coreRadius});
                if(i%6==0)
                    reactiveCurrent_.push_back({pos.x(),pos.y(),glowColor.x(),glowColor.y(),glowColor.z(),std::min(coreRadius,2.2f)});
            }
        }
        glBindFramebuffer(GL_FRAMEBUFFER,target);glViewport(0,0,w,h);
        glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);glDisable(GL_SCISSOR_TEST);
        glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
        glClearColor(.002f,.001f,.008f,1);glClear(GL_COLOR_BUFFER_BIT);
        drawMaterial(surface);
        glEnable(GL_BLEND);glBlendEquation(GL_FUNC_ADD);glBlendFunc(GL_ONE,GL_ONE);
        glEnable(GL_PROGRAM_POINT_SIZE);
        program_->bind();program_->setUniformValue("scale",QVector2D(std::min(1.f,1/aspect_),std::min(1.f,aspect_)));
        glBindVertexArray(vao_);glBindBuffer(GL_ARRAY_BUFFER,vbo_);
        // Three short temporal samples, only a subset of particles, no persistent smear.
        if(progress>=1.f){historyHead_=historyCount_=0;historyClock_=0;}
        historyClock_+=dt;
        if(progress<.96f&&(historyClock_>=.035f||historyCount_==0)){
            historyClock_=0;
            auto &sample=history_[historyHead_];sample.clear();sample.reserve(N/4);
            for(int i=0;i<N;i+=8)sample.push_back(vertices_[i]);
            historyHead_=(historyHead_+1)%3;historyCount_=std::min(3,historyCount_+1);
        }
        program_->setUniformValue("reactivePass",0);
        program_->setUniformValue("spread",1.f);
        program_->setUniformValue("glow",0);
        for(int age=historyCount_-1;age>=1;--age){
            const auto &sample=history_[(historyHead_+2-age+3)%3];
            program_->setUniformValue("gain",.09f*std::pow(.50f,float(age-1)));
            glBufferSubData(GL_ARRAY_BUFFER,0,GLsizeiptr(sample.size()*sizeof(Vertex)),sample.data());
            glDrawArrays(GL_POINTS,0,GLsizei(sample.size()));
        }
        // Composite the reactive layer without additive RGB saturation to white.
        glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
        program_->setUniformValue("reactivePass",1);
        // Sample moving contours at 25 ms intervals; retain empty samples to fade on silence.
        if(progress>=1.f){
            reactiveClock_+=dt;
            if(reactiveClock_>=.025f || reactiveCount_==0){
                reactiveClock_=std::fmod(reactiveClock_,.025f);
                reactiveHistory_[reactiveHead_].swap(reactiveCurrent_);
                reactiveHead_=(reactiveHead_+1)%ReactiveTrailCount;
                reactiveCount_=std::min(ReactiveTrailCount,reactiveCount_+1);
            }
            for(int age=reactiveCount_-1;age>=0;--age){
                const auto &sample=reactiveHistory_[(reactiveHead_-1-age+ReactiveTrailCount)%ReactiveTrailCount];
                if(sample.empty())continue;
                const float fade=std::pow(1.f-float(age)/ReactiveTrailCount,1.7f);
                glBufferSubData(GL_ARRAY_BUFFER,0,GLsizeiptr(sample.size()*sizeof(Vertex)),sample.data());
                program_->setUniformValue("spread",2.5f);
                program_->setUniformValue("glow",1);
                program_->setUniformValue("gain",.24f*fade);
                glDrawArrays(GL_POINTS,0,GLsizei(sample.size()));
                program_->setUniformValue("spread",1.25f);
                program_->setUniformValue("glow",0);
                program_->setUniformValue("gain",.30f*fade);
                glDrawArrays(GL_POINTS,0,GLsizei(sample.size()));
            }
        }
        if(!reactiveGlow_.empty()){
            glBufferSubData(GL_ARRAY_BUFFER,0,GLsizeiptr(reactiveGlow_.size()*sizeof(Vertex)),reactiveGlow_.data());
            program_->setUniformValue("glow",1);
            program_->setUniformValue("spread",3.4f);
            program_->setUniformValue("gain",.55f);
            glDrawArrays(GL_POINTS,0,GLsizei(reactiveGlow_.size()));
            program_->setUniformValue("spread",1.15f);
            program_->setUniformValue("gain",.85f);
            glDrawArrays(GL_POINTS,0,GLsizei(reactiveGlow_.size()));
        }
        glBlendFunc(GL_ONE,GL_ONE);
        program_->setUniformValue("reactivePass",0);
        glBufferSubData(GL_ARRAY_BUFFER,0,N*sizeof(Vertex),vertices_.data());
        // Soft additive halo around each luminous point, followed by its sharp core.
        program_->setUniformValue("spread",3.f);
        program_->setUniformValue("glow",1);
        program_->setUniformValue("gain",.12f);
        glDrawArrays(GL_POINTS,0,N);
        program_->setUniformValue("spread",1.f);
        program_->setUniformValue("glow",0);
        program_->setUniformValue("gain",1.f);
        glDrawArrays(GL_POINTS,0,N);
        glBindVertexArray(0);program_->release();glDisable(GL_BLEND);glDisable(GL_PROGRAM_POINT_SIZE);
        return true;
    }
    bool key(int key){
        if(key==Qt::Key_1){forced_=0;return true;}
        if(key==Qt::Key_2){forced_=1;return true;}
        if(key==Qt::Key_3){forced_=2;return true;}
        if(key==Qt::Key_0){forced_=-1;transitionCursor_=3;return true;}
        if(key==Qt::Key_M){centerExplosionRequested_=true;return true;}
        if(key==Qt::Key_C){chooseAudioTint(true);clearReactiveHistory();return true;}
        if(key==Qt::Key_V){material_=(material_+1)%MaterialCount;return true;}
        if(key==Qt::Key_R){reset();return true;}
        return false;
    }
    void reset(){centerExplosionRequested_=false;symbolCursor_=SymbolCount;regroupCursor_=RegroupCount;lastRegroup_=-1;forced_=-1;transitionCursor_=3;lastTransition_=-1;clearHistory();from_.clear();to_.clear();initial_=true;symbol_=next_=0;t_=bass_=0;}
    void release(){
        if(vao_)glDeleteVertexArrays(1,&vao_);
        if(vbo_)glDeleteBuffers(1,&vbo_);
        if(materialVao_)glDeleteVertexArrays(1,&materialVao_);
        if(reliefTexture_)glDeleteTextures(1,&reliefTexture_);
        materialVao_=reliefTexture_=0;materialProgram_.reset();reliefDirty_=true;materialFailed_=false;
        vao_=vbo_=0;program_.reset();failed_=false;clearHistory();
    }
};
