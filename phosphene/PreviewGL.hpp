#pragma once
// Linux desktop GL compatibility preview. Link with libEGL and libGL.
// Only the small subset used here is declared, so no SDK headers are needed.
#include <algorithm>
#include <cstdlib>
#ifdef _WIN32
#include "WindowsHost.hpp"
#endif
inline std::filesystem::path playerResources(){
#ifdef _WIN32
 return windowsPlayerDirectory();
#else
 return std::filesystem::canonical("/proc/self/exe").parent_path();
#endif
}
namespace preview {
using U=unsigned;
extern "C" {
void* eglGetDisplay(void*);
U eglInitialize(void*,int*,int*);
U eglBindAPI(U);
U eglChooseConfig(void*,const int*,void**,int,int*);
void* eglCreateContext(void*,void*,void*,const int*);
void* eglCreatePbufferSurface(void*,void*,const int*);
U eglMakeCurrent(void*,void*,void*,void*);
U eglDestroySurface(void*,void*);
U eglDestroyContext(void*,void*);
U eglTerminate(void*);
const unsigned char* glGetString(U);
void glBindFramebuffer(U,U);
void glGenFramebuffers(int,U*);
void glGenRenderbuffers(int,U*);
void glBindRenderbuffer(U,U);
void glRenderbufferStorage(U,U,int,int);
void glFramebufferRenderbuffer(U,U,U,U);
void glDeleteRenderbuffers(int,const U*);
void glDepthMask(unsigned char);
void glDeleteFramebuffers(int,const U*);
void glFramebufferTexture2D(U,U,U,U,int);
U glCheckFramebufferStatus(U);
void glGenTextures(int,U*);
void glBindTexture(U,U);
void glDeleteTextures(int,const U*);
void glTexParameteri(U,U,int);
void glTexImage2D(U,int,int,int,int,int,U,U,const void*);
void glViewport(int,int,int,int);
void glClearColor(float,float,float,float);
void glClear(U);
void glLoadMatrixf(const float*);
void glMatrixMode(U);
void glDisable(U);
void glEnable(U);
void glBlendFunc(U,U);
void glBegin(U);
void glEnd();
void glColor4f(float,float,float,float);
void glVertex3fv(const float*);
void glTexCoord2fv(const float*);
void glPixelStorei(U,int);
void glReadPixels(int,int,int,int,U,U,void*);
U glGetError();
}
inline void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
#ifdef FIRST_LIGHT
#include "Programs.hpp"
}
#include "Tunnel.hpp"
namespace preview {
#endif
struct Renderer{
#ifdef FIRST_LIGHT
 Programs programs;
 TunnelMaterial tunnel;
#endif
 int W=1280,H=720;
 static constexpr U FB=0x8d40,TEX=0xde1;
 void *display=nullptr,*context=nullptr,*surface=nullptr;
 struct Target{U fb=0,tex=0,depth=0;int w=1280,h=720;};
 std::map<U,Target> targets{{0,{}}};
 std::vector<Target> spare;
 std::vector<float> data;
 void resize(int w,int h){
  if(W==w&&H==h)return;
  W=w;H=h;
  targets.at(0).w=w;targets.at(0).h=h;
  select(0);
 }
 bool trees=false;
 U active=0,cubeWall=0,presetWall=0;
 void init(){
#ifdef _WIN32
  throw std::runtime_error("Offscreen EGL preview is not available on Windows");
#else
  setenv("EGL_PLATFORM","surfaceless",0);
  display=eglGetDisplay(nullptr);
  check(display&&eglInitialize(display,nullptr,nullptr)&&eglBindAPI(0x30a2),"EGL desktop initialization");
  int attrs[]={0x3033,1,0x3040,8,0x3024,8,0x3023,8,0x3022,8,0x3038};
  int pb[]={0x3057,W,0x3056,H,0x3038};
  int count=0;void* config=nullptr;
  check(eglChooseConfig(display,attrs,&config,1,&count)&&count,"EGL pbuffer config");
  context=eglCreateContext(display,config,nullptr,nullptr);
  surface=eglCreatePbufferSurface(display,config,pb);
  check(context&&surface&&eglMakeCurrent(display,surface,surface,context),"EGL context");
  std::cout<<"GL renderer "<<glGetString(0x1f01)<<"\n";
#endif
 }
 ~Renderer(){
#ifndef _WIN32
  if(display){
   eglMakeCurrent(display,nullptr,nullptr,nullptr);
   if(context)eglDestroyContext(display,context);
   if(surface)eglDestroySurface(display,surface);
   eglTerminate(display);
  }
#endif
 }
 void select(U id){
  auto& t=targets.at(id);active=id;
  glBindFramebuffer(FB,t.fb);glViewport(0,0,t.w,t.h);
 }
 void begin(U id,int w,int h){
  auto dimension=[](int n,int size){
   int v=n==-1?size:n==-2?size/2:n;
   check(v>0&&v<=8192,"render target size");return v;
  };
  auto& t=targets[id];t.w=dimension(w,W);t.h=dimension(h,H);
  for(auto it=spare.begin();it!=spare.end();++it){
   if(it->w==t.w&&it->h==t.h){
    t=*it;spare.erase(it);select(id);return;
   }
  }
  glGenTextures(1,&t.tex);glBindTexture(TEX,t.tex);
  glTexImage2D(TEX,0,0x8058,t.w,t.h,0,0x1908,0x1401,nullptr);
  for(U key:{0x2800u,0x2801u})glTexParameteri(TEX,key,0x2601);
  for(U key:{0x2802u,0x2803u})glTexParameteri(TEX,key,0x812f);
  glGenFramebuffers(1,&t.fb);select(id);
  glFramebufferTexture2D(FB,0x8ce0,TEX,t.tex,0);
  glGenRenderbuffers(1,&t.depth);glBindRenderbuffer(0x8d41,t.depth);
  glRenderbufferStorage(0x8d41,0x81a6,t.w,t.h);
  glFramebufferRenderbuffer(FB,0x8d00,0x8d41,t.depth);
  glBindRenderbuffer(0x8d41,0);
  check(glCheckFramebufferStatus(FB)==0x8cd5,"incomplete FBO");
 }
 void release(U id){
  check(id&&id!=active,"release active target");
  auto t=targets.at(id);
  if(spare.size()>=3){
   auto old=spare.front();spare.erase(spare.begin());
   glDeleteRenderbuffers(1,&old.depth);glDeleteFramebuffers(1,&old.fb);glDeleteTextures(1,&old.tex);
  }
  spare.push_back(t);
  targets.erase(id);
 }
 void clear(U mask,const float* c){
  if(mask&2)glDepthMask(1);
  glClearColor(c[0],c[1],c[2],c[3]);
  glClear((mask&1?0x4000:0)|(mask&2?0x100:0));
 }
 template<class Machine> void drawCubes(Machine& vm,U id,U first,U count){
  const auto& b=vm.buffers.at(id);
  const auto& words=vm.heap.at(b.address);
  check(size_t(first+count)*8<=words.size(),"cube buffer bounds");
  if(!active)glEnable(0xb71);
  if(vm.cubeMode==1){
   auto p=vm.matrix;
   p[0]*=1.48f;p[5]*=1.48f;
   glMatrixMode(0x1701);glLoadMatrixf(p.data());glMatrixMode(0x1700);
  }
  glBegin(4);
  for(U i=0;i<count;++i){
   float v[8];
   for(int j=0;j<8;++j)v[j]=std::bit_cast<float>(words[(first+i)*8+j]);
   float n[3]={v[2],v[3],v[4]};
   float len=std::max(.0001f,std::hypot(n[0],n[1],n[2]));
   for(auto& a:n)a/=len;
   float light=.62f+.28f*n[1]+.17f*n[2]-.1f*n[0];
   float height=std::clamp(std::abs(v[6])*.28f,0.f,1.f);
   float t=(i/36)/15.f;
   float edge=.13f*v[1];
   if(active)glColor4f(.48f,.48f,.48f,1);
   else glColor4f((.14f+1.12f*t+height*.6f)*light+edge,
    (.08f+1.12f*(1-t)*(1-t)+height*.43f)*light+edge,
    (1.42f-.38f*t+.28f*height)*light+edge,1);
   glVertex3fv(v+5);
  }
  glEnd();glDisable(0xb71);check(!glGetError(),"cube draw");
 }
 template<class Machine> void draw(Machine& vm,U id,U first,U count){
  auto& b=vm.buffers.at(id);
  const auto& frag=vm.shaders.at(vm.shader).second;
  glMatrixMode(0x1701);glLoadMatrixf(vm.matrix.data());
  glMatrixMode(0x1700);glLoadMatrixf(vm.modelView.data());
  glDisable(TEX);glDisable(0xbe2);
  if(vm.cubeMode&&b.type==3&&count>4){drawCubes(vm,id,first,count);return;}
  // Diagnostic palette: distinguish the backdrop, feedback and lit strip.
  if(trees&&b.type==3&&count>4){
   glEnable(0xb71);glColor4f(.65f,.85f,.55f,1);
   #ifdef FIRST_LIGHT
   if(programs.presetEnv){glBindTexture(TEX,programs.presetEnv);glEnable(TEX);}
#endif
   const auto& words=vm.heap.at(b.address);glBegin(7);
   for(U i=0;i<count;++i){float v[8];for(int j=0;j<8;++j)v[j]=std::bit_cast<float>(words[(first+i)*8+j]);glTexCoord2fv(v);glVertex3fv(v+5);}
   glEnd();glDisable(0xb71);return;
  }
  if(b.type==3){
   check(vm.bound[0]&&vm.bound[0]!=active,"invalid texture sample");
   bool wall=(presetWall||(vm.cubeMode&&cubeWall))&&!active&&frag=="fTexColor.glsl";
   glBindTexture(TEX,wall?(presetWall?presetWall:cubeWall):targets.at(vm.bound[0]).tex);glEnable(TEX);
   if(frag=="fTexColorToAlpha.glsl"){
    glEnable(0xbe2);glBlendFunc(1,1);glColor4f(.25f,.10f,.55f,1);
   }else if(active)glColor4f(.9f,.9f,.9f,1);
   else if(wall)glColor4f(presetWall?.65f:.30f,presetWall?.65f:.24f,presetWall?.65f:.46f,1);
   else glColor4f(.023f,.019f,.084f,1);
  }
  const int stride=b.type==5?15:b.type==4?12:b.type==3?8:6;
  data.resize(count*stride);
  const auto& words=vm.heap.at(b.address);
  check(words.size()>=size_t(first)*stride+data.size(),"buffer bounds");
  for(U j=0;j<data.size();++j)data[j]=std::bit_cast<float>(words[first*stride+j]);
#ifdef FIRST_LIGHT
  if(b.type==5){tunnel.draw(programs.ids.empty()?0:programs.ids.at(vm.shader),data,count,vm.modelView);return;}
  if(vm.cubeMode&&cubeWall&&!active&&frag=="fTexColor.glsl"){
   float zoom=.89f+.08f*std::sin(vm.wallPhase);
   for(U i=0;i<count;++i)for(int j=0;j<2;++j){
    auto& x=data[i*stride+j];x=.5f+(x-.5f)*zoom;
   }
  }
  if(programs.draw(vm.shader,data,stride,count,active))return;
#endif
  if(b.type==3 && frag=="fBlur.glsl"){
   // Soft feedback using a small additive kernel on the previous mask.
   const auto& src=targets.at(vm.bound[0]);
   glClearColor(0,0,0,0);glClear(0x4000);
   glEnable(0xbe2);glBlendFunc(1,1);
   glBegin(7);
   for(int y=-2;y<=2;++y)for(int x=-2;x<=2;++x){
    float k=(3-std::abs(x))*(3-std::abs(y))*.72f/81;
    glColor4f(k,k,k,k);
    for(U i=0;i<count;++i){
     auto v=data.data()+i*stride;
     float uv[]={v[0]+float(x)/src.w,v[1]+float(y)/src.h};
     glTexCoord2fv(uv);glVertex3fv(v+5);
    }
   }
   glEnd();check(!glGetError(),"feedback pass");return;
  }
  glBegin(7);
  for(U i=0;i<count;++i){
   const auto* v=data.data()+i*stride;
   if(b.type==3)glTexCoord2fv(v);
   else if(active)glColor4f(1,1,1,1);
   else{
    float u=std::clamp(.5f+.5f*v[3],0.f,1.f);
    float k=v[2]>.5f?1.f:.12f;
    glColor4f(k*(.1f+.88f*u),k*(.96f-.7f*u),k,1);
   }
   glVertex3fv(v+stride-3);
  }
  glEnd();check(!glGetError(),"OpenGL draw error");
 }
 void save(std::string path="captures/oscilloscope.ppm"){
  check(active==0,"unfinished target");
  std::vector<unsigned char> rgb(size_t(W)*H*3);
  glPixelStorei(0xd05,1);
  glReadPixels(0,0,W,H,0x1907,0x1401,rgb.data());
  check(!glGetError(),"frame readback");
  std::ofstream out(path,std::ios::binary);
  out<<"P6\n"<<W<<" "<<H<<"\n255\n";
  for(int y=H-1;y>=0;--y)out.write(reinterpret_cast<char*>(rgb.data()+y*W*3),W*3);
  out.close();check(bool(out),"preview write");
  check(std::count_if(rgb.begin(),rgb.end(),[](auto c){return c>120;})>500,"empty preview");
  std::cout<<"PASS GL readback "<<path<<"\n";
 }
};
}
