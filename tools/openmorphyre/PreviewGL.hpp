#pragma once
// Linux desktop GL compatibility preview. Link with libEGL and libGL.
// Only the small subset used here is declared, so no SDK headers are needed.
#include <algorithm>
#include <cstdlib>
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
void glReadPixels(int,int,int,int,U,U,void*);
U glGetError();
}
inline void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
struct Renderer{
 static constexpr int W=1280,H=720;
 static constexpr U FB=0x8d40,TEX=0xde1;
 void *display=nullptr,*context=nullptr,*surface=nullptr;
 struct Target{U fb=0,tex=0;int w=W,h=H;};
 std::map<U,Target> targets{{0,{}}};
 U active=0;
 void init(){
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
 }
 ~Renderer(){
  if(display){
   eglMakeCurrent(display,nullptr,nullptr,nullptr);
   if(context)eglDestroyContext(display,context);
   if(surface)eglDestroySurface(display,surface);
   eglTerminate(display);
  }
 }
 void select(U id){
  auto& t=targets.at(id);active=id;
  glBindFramebuffer(FB,t.fb);glViewport(0,0,t.w,t.h);
 }
 void begin(U id,int w,int h){
  auto dimension=[](int n,int size){
   int v=n==-1?size:n==-2?size/2:n;
   check(v>0&&v<=4096,"render target size");return v;
  };
  auto& t=targets[id];t.w=dimension(w,W);t.h=dimension(h,H);
  glGenTextures(1,&t.tex);glBindTexture(TEX,t.tex);
  glTexImage2D(TEX,0,0x8058,t.w,t.h,0,0x1908,0x1401,nullptr);
  for(U key:{0x2800u,0x2801u})glTexParameteri(TEX,key,0x2601);
  for(U key:{0x2802u,0x2803u})glTexParameteri(TEX,key,0x812f);
  glGenFramebuffers(1,&t.fb);select(id);
  glFramebufferTexture2D(FB,0x8ce0,TEX,t.tex,0);
  check(glCheckFramebufferStatus(FB)==0x8cd5,"incomplete FBO");
 }
 void release(U id){
  check(id&&id!=active,"release active target");
  auto t=targets.at(id);glDeleteFramebuffers(1,&t.fb);glDeleteTextures(1,&t.tex);
  targets.erase(id);
 }
 void clear(U mask,const float* c){
  glClearColor(c[0],c[1],c[2],c[3]);
  glClear((mask&1?0x4000:0)|(mask&2?0x100:0));
 }
 template<class Machine> void draw(Machine& vm,U id,U first,U count){
  auto& b=vm.buffers.at(id);
  const auto& frag=vm.shaders.at(vm.shader).second;
  glMatrixMode(0x1701);glLoadMatrixf(vm.matrix.data());
  glMatrixMode(0x1700);glLoadMatrixf(vm.modelView.data());
  glDisable(TEX);glDisable(0xbe2);
  // Diagnostic palette: distinguish the backdrop, feedback and lit strip.
  if(b.type==3){
   check(vm.bound[0]&&vm.bound[0]!=active,"invalid texture sample");
   glBindTexture(TEX,targets.at(vm.bound[0]).tex);glEnable(TEX);
   if(frag=="fTexColorToAlpha.glsl"){
    glEnable(0xbe2);glBlendFunc(1,1);glColor4f(.25f,.10f,.55f,1);
   }else if(active)glColor4f(.9f,.9f,.9f,1);
   else glColor4f(.023f,.019f,.084f,1);
  }
  const int stride=b.type==3?8:6;
  std::vector<float> data(count*stride);
  for(U j=0;j<data.size();++j)data[j]=std::bit_cast<float>(vm.deref(b.address+first*stride+j));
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
 void save(){
  check(active==0,"unfinished target");
  std::vector<unsigned char> rgb(W*H*3);
  glReadPixels(0,0,W,H,0x1907,0x1401,rgb.data());
  check(!glGetError(),"frame readback");
  std::ofstream out("captures/oscilloscope.ppm",std::ios::binary);
  out<<"P6\n"<<W<<" "<<H<<"\n255\n";
  for(int y=H-1;y>=0;--y)out.write(reinterpret_cast<char*>(rgb.data()+y*W*3),W*3);
  out.close();check(bool(out),"preview write");
  check(std::count_if(rgb.begin(),rgb.end(),[](auto c){return c>120;})>500,"empty preview");
  std::cout<<"PASS GL readback captures/oscilloscope.ppm\n";
 }
};
}
