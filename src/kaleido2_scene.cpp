#include "kaleido2_scene.h"
#include <QFile>
#include <QVector2D>
#include <QKeyEvent>
#include <algorithm>
#include <cmath>
#include <vector>

namespace {
constexpr float pi=3.14159265358979323846f;
constexpr int count=48;
float unit(float v){return std::isfinite(v)?std::clamp(v,0.f,1.f):0.f;}
float hash(int i){float x=std::sin(float(i)*127.1f+311.7f)*43758.5453f;return x-std::floor(x);}
using RGB=std::array<float,3>;
RGB mix(RGB a,RGB b,float t){t=unit(t);for(int i=0;i<3;++i)a[i]+=(b[i]-a[i])*t;return a;}
std::unique_ptr<QOpenGLShaderProgram> program(const char* vert,const char* frag){
    QFile v(QStringLiteral(":/shaders/")+vert),f(QStringLiteral(":/shaders/")+frag);
    if(!v.open(QIODevice::ReadOnly)||!f.open(QIODevice::ReadOnly))return {};
    auto p=std::make_unique<QOpenGLShaderProgram>();
    if(!p->addShaderFromSourceCode(QOpenGLShader::Vertex,v.readAll())||
       !p->addShaderFromSourceCode(QOpenGLShader::Fragment,f.readAll())||!p->link())return {};
    return p;
}
void quad(std::vector<float>& out,float x,float y,float r,RGB col){
    // Source coordinates are normalized to the radius of the visible diagonal.
    for(auto corner:{std::array<float,2>{-1,-1},{1,-1},{-1,1},{-1,1},{1,-1},{1,1}}){
        out.insert(out.end(),{x+r*corner[0],y+r*corner[1],corner[0],corner[1],col[0],col[1],col[2]});
    }
}
}
bool Kaleido2Scene::initialize(){
    if(vao_)return true;
    if(!initializeOpenGLFunctions())return false;
    fade_=program("crawler_fullscreen_vertex.vert","crawler_fade_fragment.frag");
    particle_=program("crawler_particle_vertex.vert","kaleido2_particle.frag");
    composite_=program("crawler_fullscreen_vertex.vert","kaleido2_composite.frag");
    if(!fade_||!particle_||!composite_)return false;
    glGenVertexArrays(1,&vao_);glGenVertexArrays(1,&particleVao_);glGenBuffers(1,&vbo_);
    glBindVertexArray(particleVao_);glBindBuffer(GL_ARRAY_BUFFER,vbo_);
    glBufferData(GL_ARRAY_BUFFER,count*6*7*sizeof(float),nullptr,GL_STREAM_DRAW);
    const char* names[]={"in_position","in_local","in_color"};
    const int offsets[]={0,2,4},sizes[]={2,2,3};
    for(int i=0;i<3;++i){
        const int loc=particle_->attributeLocation(names[i]);
        if(loc<0)continue;
        glEnableVertexAttribArray(loc);
        glVertexAttribPointer(loc,sizes[i],GL_FLOAT,GL_FALSE,7*sizeof(float),
                              reinterpret_cast<void*>(static_cast<quintptr>(offsets[i]*sizeof(float))));
    }
    glBindVertexArray(0);return true;
}
bool Kaleido2Scene::resize(int side){
    if(side_==side&&tex_[0])return true;
    if(tex_[0])glDeleteTextures(2,tex_.data());
    if(fbo_[0])glDeleteFramebuffers(2,fbo_.data());
    side_=side;front_=0;clear_=true;
    glGenTextures(2,tex_.data());glGenFramebuffers(2,fbo_.data());
    for(int i=0;i<2;++i){
        glBindTexture(GL_TEXTURE_2D,tex_[i]);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,side,side,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        glBindFramebuffer(GL_FRAMEBUFFER,fbo_[i]);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex_[i],0);
        if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)return false;
    }
    return true;
}
bool Kaleido2Scene::paint(float dt,int width,int height,GLuint target,float energy,float mid,float treble,float pulse){
    auto restore=[&]{glBindFramebuffer(GL_FRAMEBUFFER,target);glViewport(0,0,width,height);};
    if(failed_)return false;
    if(!initialize()){failed_=true;return false;}
    if(!resize(std::clamp(int(std::hypot(float(width),float(height))*.55f),384,1024))){
        restore();failed_=true;return false;
    }
    dt=std::isfinite(dt)?std::clamp(dt,0.f,.1f):0.f;
    float blend=1.f-std::pow(.88f,dt*60.f);
    bass_+=(unit(energy)-bass_)*blend;mid_+=(unit(mid)-mid_)*blend;
    treble_+=(unit(treble)-treble_)*blend;
    kick_=std::max(unit(pulse),kick_*std::exp(-dt*5.f));
    time_+=dt;rotation_=std::fmod(rotation_+dt*(.045f+.055f*mid_),2.f*pi);
    const float bass=unit(bass_+.28f*kick_);
    const float palette=.5f+.5f*std::sin(time_*2.f*pi/36.f+palette_);
    const float half=pi/sectors_;
    glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);glDisable(GL_BLEND);glDisable(GL_SCISSOR_TEST);
    glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
    if(clear_){
        for(GLuint f:fbo_){glBindFramebuffer(GL_FRAMEBUFFER,f);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);}
        clear_=false;
    }
    const int back=1-front_;
    glBindFramebuffer(GL_FRAMEBUFFER,fbo_[back]);glViewport(0,0,side_,side_);
    glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,tex_[front_]);
    fade_->bind();fade_->setUniformValue("previous_frame",0);
    fade_->setUniformValue("decay",std::exp(-dt*3.4f));
    glBindVertexArray(vao_);glDrawArrays(GL_TRIANGLES,0,3);fade_->release();
    std::vector<float> vertices;vertices.reserve(count*6*7);
    for(int i=0;i<count;++i){
        const float lane=(i+.5f)/count,phase=hash(i+81)*2.f*pi;
        const float wave=std::sin(time_*(.58f+.30f*hash(i+11))+phase);
        const float flow=.5f+.5f*std::sin(time_*.19f+lane*7.f);
        // Keep the entire canonical wedge populated; no central-only crop.
        const float r=.025f+.96f*lane+.035f*wave+.012f*bass;
        const float a=half*(.08f+.84f*(.5f+.5f*std::sin(phase+time_*.51f+r*4.f+.7f*mid_)));
        const float size=(.024f+.027f*hash(i+30))*(1.f+.42f*bass+.14f*wave);
        RGB color;
        switch(i%5){
        case 0:case 1:color=mix({1,.18f,0},{1,.67f,.06f},.25f+.45f*flow+.25f*bass);break;
        case 2:color=mix({.46f,.015f,1},{1,.015f,.36f},palette*.75f);break;
        case 3:color=mix({.015f,.15f,1},{0,.85f,1},.32f+.55f*treble_);break;
        default:color=mix({.55f,.015f,1},{.04f,.25f,1},flow);break;
        }
        const float gain=(.48f+.28f*bass+.16f*treble_)*(.85f+.15f*wave);
        for(float& c:color)c*=gain;
        quad(vertices,r*std::sin(a),r*std::cos(a),size,color);
    }
    glBindVertexArray(particleVao_);glBindBuffer(GL_ARRAY_BUFFER,vbo_);
    glBufferSubData(GL_ARRAY_BUFFER,0,GLsizeiptr(vertices.size()*sizeof(float)),vertices.data());
    glEnable(GL_BLEND);glBlendEquation(GL_FUNC_ADD);glBlendFunc(GL_ONE,GL_ONE);
    particle_->bind();particle_->setUniformValue("deposit",1.f-std::exp(-std::max(dt,.001f)*24.f));
    glDrawArrays(GL_TRIANGLES,0,GLsizei(vertices.size()/7));particle_->release();
    glDisable(GL_BLEND);front_=back;
    restore();
    glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,tex_[front_]);
    composite_->bind();composite_->setUniformValue("trail",0);
    composite_->setUniformValue("resolution",QVector2D(width,height));
    composite_->setUniformValue("sector_half",half);
    composite_->setUniformValue("rotation",rotation_);
    composite_->setUniformValue("elapsed",time_);
    composite_->setUniformValue("bass",bass);
    composite_->setUniformValue("treble",treble_);
    glBindVertexArray(vao_);glDrawArrays(GL_TRIANGLES,0,3);composite_->release();
    glBindVertexArray(0);glBindTexture(GL_TEXTURE_2D,0);
    return true;
}
bool Kaleido2Scene::key(int key){
    if(key==Qt::Key_C){palette_=std::fmod(palette_+pi*.5f,2.f*pi);return true;}
    if(key==Qt::Key_S||key==Qt::Key_Space){sectors_=sectors_==8?6:sectors_==6?10:8;clear_=true;return true;}
    return false;
}
void Kaleido2Scene::reset(){time_=rotation_=bass_=mid_=treble_=kick_=palette_=0;sectors_=8;clear_=true;}
void Kaleido2Scene::release(){
    if(vao_){glDeleteVertexArrays(1,&vao_);glDeleteVertexArrays(1,&particleVao_);glDeleteBuffers(1,&vbo_);}
    if(tex_[0])glDeleteTextures(2,tex_.data());
    if(fbo_[0])glDeleteFramebuffers(2,fbo_.data());
    vao_=particleVao_=vbo_=0;tex_.fill(0);fbo_.fill(0);
    side_=front_=0;fade_.reset();particle_.reset();composite_.reset();clear_=true;failed_=false;
}
