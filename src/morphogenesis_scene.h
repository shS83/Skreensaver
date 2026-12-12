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
#include <vector>

class MorphogenesisScene : protected QOpenGLFunctions_3_3_Core {
    static constexpr int N=144000;
    static constexpr int SymbolCount=47;
    static constexpr float pi=3.14159265358979323846f;
    struct Point { QVector2D p,n; float edge; };
    struct Vertex { float x,y,r,g,b,radius; };
    std::vector<Point> from_,to_;
    std::vector<QVector2D> start_,scatter_,blastVelocity_;
    std::vector<Vertex> vertices_;
    std::array<std::vector<Vertex>,3> history_;
    int historyHead_=0,historyCount_=0;
    float historyClock_=0;
    void clearHistory(){historyHead_=historyCount_=0;historyClock_=0;}
    std::unique_ptr<QOpenGLShaderProgram> program_;
    GLuint vao_=0,vbo_=0;
    std::mt19937 rng_{7231};
    int symbol_=0,next_=0,mode_=0,forced_=-1;
    std::array<int,3> transitionBag_{{0,1,2}};
    int transitionCursor_=3,lastTransition_=-1;
    static constexpr int MaterialCount=6;
    int material_=0;
    float gradientAngle_=0.f;
    int gradientPalette_=0;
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
        return q.edge*(bass_*.22f*(.85f+.15f*std::sin(phase*6*pi-clock_*5.f)) + .11f*std::abs(wave));
    }
    bool initial_=true,failed_=false;
    float rand01(){return std::generate_canonical<float,24>(rng_);}
    static float ease(float x){x=std::clamp(x,0.f,1.f);return x*x*(3-2*x);}
    static QVector2D mix(QVector2D a,QVector2D b,float u){return a*(1-u)+b*u;}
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
            pixels.push_back({QVector2D((x-256)/256.f,(256-y)/256.f),n,edge});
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
    void prepare(int mode){
        mode_=mode;t_=0;
        next_=initial_?0:(symbol_+1+int(rand01()*(SymbolCount-1)))%SymbolCount;
        material_=int(rand01()*MaterialCount);
        gradientAngle_=rand01()*2*pi;
        gradientPalette_=int(rand01()*8);
        to_=shape(next_);
        for(int tries=0;to_.empty()&&tries<SymbolCount;++tries){
            next_=(next_+1)%SymbolCount;
            if(next_==symbol_&&!initial_)next_=(next_+1)%SymbolCount;
            to_=shape(next_);
        }
        if(to_.empty()){next_=8;to_=shape(next_);}
        if(initial_)from_=to_;
        start_.resize(N);scatter_.resize(N);blastVelocity_.resize(N);
        for(int i=0;i<N;++i){
            start_[i]=initial_?outside(i,aspect_):from_[i].p+from_[i].n*displacement(from_[i],i);
            float a=rand01()*2*pi;
            QVector2D d(std::cos(a),std::sin(a));
            if(mode==2&&!initial_){
                d=from_[i].p.normalized()+d*.35f;if(d.lengthSquared()<.001f)d=QVector2D(1,0);d.normalize();
                const float speed=.20f+3.8f*std::pow(rand01(),1.7f);
                const float duration=1.74f;
                QVector2D velocity=d*speed;
                QVector2D end=start_[i]+velocity*duration+QVector2D(0,-1.7f*duration*duration);
                scatter_[i]=end;blastVelocity_[i]=velocity;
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
vec3 environment(vec3 r){
    // Broad studio softboxes, not repeating stripes or terrain noise.
    float key=exp(-pow((r.x+.43)/.38,2.)-pow((r.y-.48)/.25,2.));
    float fill=exp(-pow((r.x-.62)/.30,2.)-pow((r.y+.15)/.55,2.));
    float rim=exp(-pow((r.y+.80)/.18,2.));
    return vec3(.035,.045,.075)+vec3(.92,.96,1.)*key+vec3(.18,.42,.90)*fill+vec3(.63,.24,.85)*rim;
}
float depthAt(vec2 p){vec4 m=texture(relief,p);return m.g;}
void main(){
    vec4 m=texture(relief,uv);
    float mask=m.r;
    if(mask<.01)discard;
    vec2 stepUV=vec2(1./512.);
    float h=depthAt(uv);
    vec2 gradient=vec2(depthAt(uv+vec2(stepUV.x,0))-depthAt(uv-vec2(stepUV.x,0)),
                       depthAt(uv+vec2(0,stepUV.y))-depthAt(uv-vec2(0,stepUV.y)));
    vec3 n=normalize(vec3(-gradient*11.,1.));
    vec3 light=normalize(vec3(-.45+.18*sin(time*.45),.70,.65));
    float diffuse=max(0.,dot(n,light));
    vec3 reflection=reflect(vec3(0,0,-1),n);
    vec3 env=environment(reflection);
    float spec=pow(max(0.,dot(n,normalize(light+vec3(0,0,1)))),48.);
    vec3 col;
    if(material==0 || material==1){
        // Smooth warm metals, with broad studio highlights.
        vec3 base=material==0?vec3(.83,.57,.17):vec3(.74,.32,.16);
        vec3 shadow=material==0?vec3(.16,.085,.018):vec3(.15,.045,.025);
        vec3 highlight=material==0?vec3(1.,.91,.65):vec3(1.,.76,.60);
        float soft=pow(max(0.,dot(n,normalize(light+vec3(0,0,1)))),12.);
        col=mix(shadow,base,.18+.82*diffuse);
        col+=highlight*(soft*.26+spec*.32);
        col+=base*env*.38;
    }else if(material==2){
        float flow=noise(uv*12.+vec2(time*.23,-time*.18));
        float filament=pow(.5+.5*sin(uv.y*42.+flow*8.-time*2.),5.);
        col=tint*(.22+.9*flow+filament*.8)+vec3(.25,.55,1.)*filament*.45;
        col*=.6+.4*diffuse;
    }else{
        // Flat color surfaces: no bevel, noise or simulated reflections.
        vec2 p=uv-.5;
        float t;
        if(material==3){
            t=clamp(dot(p,vec2(cos(gradientAngle),sin(gradientAngle)))*1.45+.5,0.,1.);
        }else if(material==4){
            t=clamp(length(p)*2.6,0.,1.);
        }else{
            t=fract((atan(p.y,p.x)-gradientAngle)/6.28318530718+1.);
        }
        if(material==5){
            // Closed color cycle, with no visible seam at 360 degrees.
            float f=t*3.;
            if(f<1.)col=mix(gradientA,gradientB,smoothstep(0.,1.,f));
            else if(f<2.)col=mix(gradientB,gradientC,smoothstep(0.,1.,f-1.));
            else col=mix(gradientC,gradientA,smoothstep(0.,1.,f-2.));
        }else{
            col=t<.5?mix(gradientA,gradientB,smoothstep(0.,.5,t))
                     :mix(gradientB,gradientC,smoothstep(.5,1.,t));
        }
    }
    frag=vec4(clamp(col,0.,1.),mask*amount);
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
        std::vector<float> d(S*S);
        for(int y=0;y<S;++y)for(int x=0;x<S;++x)
            d[y*S+x]=qRed(symbolMask_.pixel(x,y))>127?1000.f:0.f;
        constexpr float diagonal=1.41421356f;
        for(int y=1;y<S-1;++y)for(int x=1;x<S-1;++x){
            int i=y*S+x;
            d[i]=std::min({d[i],d[i-1]+1,d[i-S]+1,d[i-S-1]+diagonal,d[i-S+1]+diagonal});
        }
        for(int y=S-2;y>0;--y)for(int x=S-2;x>0;--x){
            int i=y*S+x;
            d[i]=std::min({d[i],d[i+1]+1,d[i+S]+1,d[i+S+1]+diagonal,d[i+S-1]+diagonal});
        }
        // Estimate local stroke radius by propagating maximal inscribed disks.
        // Every stroke rises to its own medial ridge, including narrow strokes.
        // Local thickness from nearby medial maxima, then a smooth dome profile.
        std::vector<float> height(S*S,0.f);
        for(int y=1;y<S-1;++y)for(int x=1;x<S-1;++x){
            int i=y*S+x;if(d[i]<=0)continue;
            // Follow increasing distance to the local medial axis.
            int j=i;
            for(int k=0;k<256;++k){
                int best=j;
                for(int off:{-1,1,-S,S,-S-1,-S+1,S-1,S+1})
                    if(d[j+off]>d[best]+.001f)best=j+off;
                if(best==j)break;j=best;
            }
            float u=std::clamp(d[i]/std::max(1.f,d[j]),0.f,1.f);
            height[i]=std::sin(u*pi*.5f);
        }
        // Separable Gaussian convolution, followed by a restrained unsharp mask.
        auto gaussian=[&](const std::vector<float>& src,float sigma){
            int radius=int(std::ceil(sigma*3.f));
            std::vector<float> kernel(2*radius+1),horizontal(S*S),out(S*S);
            float total=0;
            for(int k=-radius;k<=radius;++k){
                float v=std::exp(-float(k*k)/(2*sigma*sigma));
                kernel[k+radius]=v;total+=v;
            }
            for(float &v:kernel)v/=total;
            for(int y=0;y<S;++y)for(int x=0;x<S;++x){
                float sum=0;
                for(int k=-radius;k<=radius;++k)
                    sum+=src[y*S+std::clamp(x+k,0,S-1)]*kernel[k+radius];
                horizontal[y*S+x]=sum;
            }
            for(int y=0;y<S;++y)for(int x=0;x<S;++x){
                float sum=0;
                for(int k=-radius;k<=radius;++k)
                    sum+=horizontal[std::clamp(y+k,0,S-1)*S+x]*kernel[k+radius];
                out[y*S+x]=sum;
            }
            return out;
        };
        auto small=gaussian(height,2.4f);
        auto wide=gaussian(height,6.2f);
        for(int i=0;i<S*S;++i)
            height[i]=std::clamp(small[i]+.88f*(small[i]-wide[i]),0.f,1.f);
        height=gaussian(height,.9f);
        // Native floating-point texture avoids quantized height-map gradients.
        std::vector<float> packed(S*S*2);
        for(int y=0;y<S;++y)for(int x=0;x<S;++x){
            int i=((S-1-y)*S+x)*2;
            packed[i]=qRed(symbolMask_.pixel(x,y))/255.f;
            packed[i+1]=height[y*S+x];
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
        materialProgram_->setUniformValue("gradientA",color(gradientPalette_,0.f)*.38f);
        materialProgram_->setUniformValue("gradientB",color(gradientPalette_+1,.25f)*.80f);
        materialProgram_->setUniformValue("gradientC",color(gradientPalette_+3,.5f));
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
out vec4 frag;
void main(){float r=length(gl_PointCoord*2.0-1.0);if(r>=1.0)discard;
float a=glow==1 ? exp(-r*r*4.5)*(1.0-smoothstep(.65,1.0,r)) : 1.0-smoothstep(.52,1.0,r);
frag=vec4(c*a*gain,a*gain);}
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
        dt=std::clamp(dt,0.f,.1f);
        clock_+=dt;
        float input=std::clamp(energy*.05f+pulse*1.25f,0.f,1.f);
        bass_+=(input-bass_)*(1-std::exp(-dt/(input>bass_?.006f:.10f)));
        if(to_.empty())prepare(2);
        t_+=dt;
        float transition=initial_?4.f:mode_==0?4.f:mode_==1?4.5f:6.f;
        if(t_>=transition+8.f){
            from_=std::move(to_);symbol_=next_;initial_=false;
            prepare(chooseTransition());
            transition=mode_==0?4.f:mode_==1?4.5f:6.f;
        }
        vertices_.resize(N);
        float progress=std::clamp(t_/transition,0.f,1.f);
        float formed=t_-transition;
        float white=ease(formed/.25f)*(1.f-ease((formed-.25f)/.65f));
        float surface=ease((formed-.20f)/.85f)*(1.f-ease((formed-7.15f)/.85f));
        if(surface>0.f && !initMaterial())surface=0.f;
        for(int i=0;i<N;++i){
            float lane=float(i%113)/112.f;
            float u=ease((progress-.17f*lane)/(.83f));
            const auto &q=to_[i];
            QVector2D dest=q.p+q.n*displacement(q,i);
            QVector2D pos;
            if(initial_){pos=mix(start_[i],dest,u);pos+=QVector2D(std::sin(lane*8+u*6),std::cos(lane*8+u*6))*(.28f*std::sin(pi*u));}
            else if(mode_==0){pos=mix(start_[i],dest,u);pos+=QVector2D(std::sin(i*.013f),std::cos(i*.013f))*(.12f*std::sin(pi*u));}
            else if(mode_==1){
                if(progress<.38f)pos=mix(start_[i],scatter_[i],ease(progress/.38f));
                else pos=mix(scatter_[i],dest,ease((progress-.38f)/.62f));
            }else{
                if(progress<.29f){float seconds=progress/.29f*1.74f;pos=start_[i]+blastVelocity_[i]*seconds+QVector2D(0,-1.7f*seconds*seconds);}
                else if(progress<.40f)pos=scatter_[i];
                else {float v=ease(((progress-.40f)/.60f-.19f*lane)/.81f);pos=mix(scatter_[i],dest,v);pos+=QVector2D(std::sin(lane*9+v*7),std::cos(lane*9+v*7))*(.35f*std::sin(pi*v));}
            }
            float hue=.5f+.5f*std::sin(q.p.x()*3+q.p.y()*2);
            const auto &old=from_[i].p;
            float oldHue=.5f+.5f*std::sin(old.x()*3+old.y()*2);
            QVector3D c=color(symbol_,oldHue)*(1-u)+color(next_,hue)*u;
            // Keep flying particles bright while retaining color in the dense symbol.
            float flight=std::min(ease(progress/.10f),1.f-ease((progress-.78f)/.22f));
            if(initial_)flight=1.f-ease((progress-.78f)/.22f);
            unsigned hash=unsigned(i)*2654435761u;hash^=hash>>16;
            float selector=float(hash%1000u)/1000.f;
            float radius=selector<.70f?1.f:selector<.90f?2.f:selector<.97f?3.f:selector<.99f?4.f:5.f;
            float gain=(.14f+.74f*flight+.10f*bass_+.05f*treble)/std::sqrt(radius);
            c=c*(1-white)+QVector3D(1,1,1)*white;
            // Interior particles reveal the relief; audio-reactive edge particles stay luminous.
            gain*=1.f-surface*.92f*(1.f-q.edge);
            if(material_>=3 && surface>0.f){
                // Keep the existing reactive positions; emphasize only their edge color.
                float stroke=surface*q.edge;
                QVector3D rim=color(gradientPalette_+3,.5f)*.65f+QVector3D(.35f,.35f,.35f);
                c=c*(1.f-stroke*.8f)+rim*(stroke*.8f);
                gain*=1.f+stroke*.65f;
            }
            c*=gain;vertices_[i]={pos.x(),pos.y(),c.x(),c.y(),c.z(),radius};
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
        if(progress>=1.f)clearHistory();
        historyClock_+=dt;
        if(progress<.96f&&(historyClock_>=.035f||historyCount_==0)){
            historyClock_=0;
            auto &sample=history_[historyHead_];sample.clear();sample.reserve(N/4);
            for(int i=0;i<N;i+=8)sample.push_back(vertices_[i]);
            historyHead_=(historyHead_+1)%3;historyCount_=std::min(3,historyCount_+1);
        }
        program_->setUniformValue("spread",1.f);
        program_->setUniformValue("glow",0);
        for(int age=historyCount_-1;age>=1;--age){
            const auto &sample=history_[(historyHead_+2-age+3)%3];
            program_->setUniformValue("gain",.09f*std::pow(.50f,float(age-1)));
            glBufferSubData(GL_ARRAY_BUFFER,0,GLsizeiptr(sample.size()*sizeof(Vertex)),sample.data());
            glDrawArrays(GL_POINTS,0,GLsizei(sample.size()));
        }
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
        if(key==Qt::Key_M){material_=(material_+1)%MaterialCount;return true;}
        if(key==Qt::Key_R){reset();return true;}
        return false;
    }
    void reset(){forced_=-1;transitionCursor_=3;lastTransition_=-1;clearHistory();from_.clear();to_.clear();initial_=true;symbol_=next_=0;t_=bass_=0;}
    void release(){
        if(vao_)glDeleteVertexArrays(1,&vao_);
        if(vbo_)glDeleteBuffers(1,&vbo_);
        if(materialVao_)glDeleteVertexArrays(1,&materialVao_);
        if(reliefTexture_)glDeleteTextures(1,&reliefTexture_);
        materialVao_=reliefTexture_=0;materialProgram_.reset();reliefDirty_=true;materialFailed_=false;
        vao_=vbo_=0;program_.reset();failed_=false;clearHistory();
    }
};
