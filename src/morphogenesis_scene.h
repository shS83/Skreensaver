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
    static constexpr int SymbolCount=23;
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
    int material_=0;
    QImage symbolMask_;
    GLuint reliefTexture_=0,materialVao_=0;
    bool reliefDirty_=true;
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
        const QStringList glyphs={QString::fromUtf8("γ"),QString::fromUtf8("∞"),QString::fromUtf8("Ω"),QString::fromUtf8("Φ"),QString::fromUtf8("♡"),QString::fromUtf8("⯗"),QString::fromUtf8("⦕"),QString::fromUtf8("⦖"),QString::fromUtf8("〶"),QString::fromUtf8("⦉"),QString::fromUtf8("⥊"),QString::fromUtf8("ꚼ"),QString::fromUtf8("🜲"),QString::fromUtf8("🝪"),QString::fromUtf8("🝜"),QString::fromUtf8("Ɣ"),QString::fromUtf8("☯"),QString::fromUtf8("⚛"),QString::fromUtf8("☀")};
        if(index<5 || (index>=9 && index<SymbolCount)){
            QPainterPath path;path.addText(0,0,f,glyphs[index<5?index:index-4]);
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
        if(pixels.empty())pixels.push_back({{}, {},0});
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
        material_=int(rand01()*4);
        to_=shape(next_);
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
            c*=gain;vertices_[i]={pos.x(),pos.y(),c.x(),c.y(),c.z(),radius};
        }
        glBindFramebuffer(GL_FRAMEBUFFER,target);glViewport(0,0,w,h);
        glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);glDisable(GL_SCISSOR_TEST);
        glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
        glClearColor(.002f,.001f,.008f,1);glClear(GL_COLOR_BUFFER_BIT);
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
        if(key==Qt::Key_M){material_=(material_+1)%4;return true;}
        if(key==Qt::Key_R){reset();return true;}
        return false;
    }
    void reset(){forced_=-1;transitionCursor_=3;lastTransition_=-1;clearHistory();from_.clear();to_.clear();initial_=true;symbol_=next_=0;t_=bass_=0;}
    void release(){
        if(vao_)glDeleteVertexArrays(1,&vao_);
        if(vbo_)glDeleteBuffers(1,&vbo_);
        vao_=vbo_=0;program_.reset();failed_=false;clearHistory();
    }
};
