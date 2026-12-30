#pragma once
#ifndef _WIN32
#include <dlfcn.h>
#endif
namespace preview {
extern "C" {
void glActiveTexture(U);
void glMultiTexCoord3fv(U,const float*);
void glGenerateMipmap(U);
int glGetUniformLocation(U,const char*);
void glUniform1i(int,int);
void glNormal3fv(const float*);
void glUseProgram(U);
}
struct TunnelMaterial {
 U base=0,bump=0;
 float level=0;
 static U upload(int w,int h,const unsigned char* pixels,int channels=3){
  U id=0; glGenTextures(1,&id);glBindTexture(0xde1,id);
  glPixelStorei(0xcf5,1);
  glTexImage2D(0xde1,0,channels==4?0x8058:0x8051,w,h,0,channels==4?0x1908:0x1907,0x1401,pixels);
  glTexParameteri(0xde1,0x2801,0x2703);glGenerateMipmap(0xde1);
  check(!glGetError(),"texture upload failed");return id;
 }
 enum class Filter { None, Grey, Hue };
 static U image(const std::string& path,bool flipY=true,bool alpha=false,Filter filter=Filter::None){
#ifdef _WIN32
  int w=0,h=0,n=4;
  auto pixels=windowsImage(path,w,h);
  int stride=w*4;
  const auto* data=pixels.data();
#else
  // Optional decoder. Copy rows so image stride and alpha are independent of GL.
  struct Lib{
   void* lib=dlopen("libgdk_pixbuf-2.0.so.0",RTLD_NOW);
   ~Lib(){if(lib)dlclose(lib);}
   void* get(const char* name){
    auto f=lib?dlsym(lib,name):nullptr;
    if(!f)throw std::runtime_error("Need gdk-pixbuf2 for image textures");
    return f;
   }
  };
  static Lib lib;
  auto load=reinterpret_cast<void*(*)(const char*,void**)>(lib.get("gdk_pixbuf_new_from_file"));
  auto unref=reinterpret_cast<void(*)(void*)>(lib.get("g_object_unref"));
  std::unique_ptr<void,void(*)(void*)> p(load(path.c_str(),nullptr),unref);
  if(!p)throw std::runtime_error("Image decode failed: "+path);
  auto get=[&](const char* n){return reinterpret_cast<int(*)(void*)>(lib.get(n))(p.get());};
  int w=get("gdk_pixbuf_get_width"),h=get("gdk_pixbuf_get_height");
  int stride=get("gdk_pixbuf_get_rowstride"),n=get("gdk_pixbuf_get_n_channels");
  check(w>0&&h>0&&w<=8192&&h<=8192&&(n==3||n==4),"unsupported tunnel texture");
  auto data=reinterpret_cast<unsigned char*(*)(void*)>(lib.get("gdk_pixbuf_get_pixels"))(p.get());
  #endif
  int channels=alpha&&n==4?4:3;
  std::vector<unsigned char> rgb(size_t(w)*h*channels);
  // R5 hue(-1) is interpreted as one random hue rotation per texture load.
  float shift=0;
  if(filter==Filter::Hue)shift=std::uniform_real_distribution<float>(0,6)(textureRng());
  for(int y=0;y<h;y++)for(int x=0;x<w;x++){
   auto src=data+(flipY?h-1-y:y)*stride+x*n;
   auto dst=rgb.data()+channels*(y*w+x);
   std::copy_n(src,channels,dst);
   if(filter==Filter::Grey){
    dst[0]=dst[1]=dst[2]=(54*src[0]+183*src[1]+19*src[2]+128)/256;
   }else if(filter==Filter::Hue){
    float r=src[0],g=src[1],b=src[2];
    float lo=std::min({r,g,b}),hi=std::max({r,g,b}),chroma=hi-lo;
    if(chroma==0)continue;
    float hue=hi==r?(g-b)/chroma:hi==g?2+(b-r)/chroma:4+(r-g)/chroma;
    for(int k=0;k<3;k++){
     float u=std::fmod(hue+shift+6+4*k,6.f);
     dst[k]=std::lround(lo+chroma*std::clamp(std::abs(u-3)-1,0.f,1.f));
    }
   }
  }
  return upload(w,h,rgb.data(),channels);
 }
 static std::mt19937& textureRng(){
  static std::mt19937 generator{std::random_device{}()};
  return generator;
 }
 void init(const std::string& texture,const std::string& normal){
  glActiveTexture(0x84c0);
  if(texture.empty()){
   constexpr int N=1024;
   std::vector<unsigned char> rgb(N*N*3);
   for(int y=0;y<N;y++)for(int x=0;x<N;x++){
    float a=std::abs(x%128-64),b=std::abs(y%128-64);
    float d=std::min(64-a,64-b);
    float glow=std::exp(-d*.18f),line=std::exp(-d*d*.65f);
    float t=.5f+.5f*std::cos(.006135923f*x*2);
    float panel=(1.f-std::hypot(a,b)/96.f)*.14f+((x/128+y/128)%2)*.025f;
    float light=glow*.52f+line*.46f;
    auto put=[&](int i,float v){rgb[3*(N*y+x)+i]=static_cast<unsigned char>(255*std::clamp(v,0.f,1.f));};
    put(0,.026f+panel*.4f+light*(.12f+.74f*t)+.18f*line);
    put(1,.018f+panel*.3f+light*(.87f-.66f*t)+.22f*line);
    put(2,.085f+panel+light);
   }
   base=upload(N,N,rgb.data());
  }else base=image(texture);
  if(!normal.empty())bump=image(normal);
  std::cout<<"Tunnel texture "<<(texture.empty()?"generated grid":texture)<<" bump "<<(normal.empty()?"off":normal)<<'\n';
 }
 void draw(U program,const std::vector<float>& data,U count,const std::array<float,16>& m){
  glEnable(0xb71);glEnable(0xde1);glBindTexture(0xde1,base);
  if(program){
   glUseProgram(program);glUniform1i(glGetUniformLocation(program,"tex"),0);
   if(bump){
    glActiveTexture(0x84c1);glBindTexture(0xde1,bump);
    glUniform1i(glGetUniformLocation(program,"bump"),1);glActiveTexture(0x84c0);
   }
  }
  glBegin(7);
  for(U i=0;i<count;++i){
   const auto* v=data.data()+15*i;
   float z=-(m[2]*v[12]+m[6]*v[13]+m[10]*v[14]+m[14]);
   float fade=std::clamp((39-z)/24,.03f,1.f);
   float lum=fade*(.72f+.28f*level);
   glColor4f(lum,lum,fade,1);
   glTexCoord2fv(v);
   if(bump){glMultiTexCoord3fv(0x84c1,v+3);glMultiTexCoord3fv(0x84c2,v+6);}
   glNormal3fv(v+9);glVertex3fv(v+12);
  }
  glEnd();glUseProgram(0);glDisable(0xb71);
  check(!glGetError(),"tunnel draw");
 }
};
}
