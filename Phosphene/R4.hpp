#pragma once
namespace preview {
struct R4 {
 struct Scene {const char *id,*title,*image,*model;};
 static constexpr Scene scenes[]={
#include "R4List.hpp"
 };
 static int find(const std::string& id){
  for(int i=0;i<int(std::size(scenes));++i)if(id==scenes[i].id)return i;
  return -1;
 }
 using V=std::array<float,3>;
 std::vector<V> vertices;
 PostFX::Layer layer[2]{};
 U field=0,mesh=0,resolve=0,tex=0,depth=0;
 int mode=-1,side=0;
 float t=0,phase=0,lo=0,mid=0,hi=0;
 ~R4(){
  for(auto& l:layer)PostFX::destroy(l);
  for(U p:{field,mesh,resolve})if(p)glDeleteProgram(p);
  glDeleteTextures(1,&tex);glDeleteRenderbuffers(1,&depth);
 }
 void loadModel(const std::filesystem::path& path){
  std::ifstream in(path);std::string line;
  V a{1e8,1e8,1e8},b{-1e8,-1e8,-1e8};
  while(std::getline(in,line)){
   std::istringstream s(line);V v{};
   if(!(s>>v[0]))continue;
   for(int j=0;j<3;j++){
    if(j&&!(s>>v[0]))throw std::runtime_error("short R4 triangle");
    if(!(s>>v[1]>>v[2]))throw std::runtime_error("invalid R4 model");
    vertices.push_back(v);
    for(int k=0;k<3;k++){a[k]=std::min(a[k],v[k]);b[k]=std::max(b[k],v[k]);}
   }
  }
  float size=std::max({b[0]-a[0],b[1]-a[1],b[2]-a[2]});
  check(size>0,"empty R4 model");
  for(auto& v:vertices)for(int k=0;k<3;k++)v[k]=(2*v[k]-a[k]-b[k])/size;
 }
 void init(int id){
  mode=id;
  auto dir=std::filesystem::canonical("/proc/self/exe").parent_path();
  auto assets=dir/"R4-assets";
  glActiveTexture(0x84c0);
  if(id==28){
   std::mt19937 rng(2920);
   std::vector<unsigned char> noise(256*256*4);
   for(auto& c:noise)c=static_cast<unsigned char>(rng()&255);
   tex=TunnelMaterial::upload(256,256,noise.data(),4);
   glTexParameteri(0xde1,0x2801,0x2601);
  }else if(*scenes[id].image)tex=TunnelMaterial::image((assets/scenes[id].image).string(),true,true);
  if(*scenes[id].model)loadModel(assets/scenes[id].model);
  Programs loader;
  auto link=[&](const char* vs,const char* fs){
   U v=loader.compile(dir/vs,0x8b31),f=loader.compile(dir/fs,0x8b30);
   U p=glCreateProgram();glAttachShader(p,v);glAttachShader(p,f);glLinkProgram(p);
   glDeleteShader(v);glDeleteShader(f);
   int ok=0;glGetProgramiv(p,0x8b82,&ok);
   if(!ok){char msg[2048]={};glGetProgramInfoLog(p,sizeof msg,nullptr,msg);
    glDeleteProgram(p);throw std::runtime_error(std::string(fs)+msg);}
   return p;
  };
  field=link("PostFX.vert",id==28?"Ice.frag":"R4.frag");
  if(id!=28)mesh=link("R4.vert","R4Light.frag");
  resolve=link("PostFX.vert","Resolve.frag");
 }
 void geometry(const Monitor& audio){
  if(!vertices.empty()){
   glEnable(0xb71);glDepthMask(1);glClear(0x100);
   glBegin(4);for(auto& v:vertices)glVertex3fv(v.data());glEnd();
   glDisable(0xb71);return;
  }
  if(mode==4||mode==42){
   for(int ch=0;ch<2;ch++){
    glBegin(5);
    for(int i=0;i<=512;i++){
     float val=audio.stereo[ch][(audio.pos+4096-512+(i%512))%4096];
     for(float j:{-1.f,1.f}){
      float p[]={i/512.f,val,j*(ch+1)};glVertex3fv(p);
     }
    }
    glEnd();
   }
   return;
  }
  int n=mode==2?32:mode==3?7:mode==26?12:mode==19?19:mode==39?60:mode==41?24:0;
  if(!n)return;
  for(int j=0;j<n;j++){
   glBegin(5);
   for(int i=0;i<=96;i++)for(float k:{-1.f,1.f}){
    float p[]={i/96.f,float(j)/n,k};glVertex3fv(p);
   }
   glEnd();
  }
 }
 void draw(int w,int h,float dt,const Spectrum& fft,const Monitor& audio,const PostFX& post){
  auto env=[&](float& x,int a,int b){
   float peak=*std::max_element(fft.bands.begin()+a,fft.bands.begin()+b);
   x+=(peak-x)*(1-std::exp(-dt*(peak>x?25:6)));
  };
  env(lo,0,3);env(mid,3,10);env(hi,10,16);
  t+=dt;phase+=dt*(.65f+1.4f*lo+.55f*mid);
  glActiveTexture(0x84c0);glDisable(0xb71);glDisable(0xbe2);glDisable(0xc11);glDisable(0xb44);
  bool cold=layer[0].w!=w||layer[0].h!=h;
  if(cold){
   glDeleteRenderbuffers(1,&depth);depth=0;
   if(!vertices.empty()){
    glGenRenderbuffers(1,&depth);glBindRenderbuffer(0x8d41,depth);
    glRenderbufferStorage(0x8d41,0x81a6,w,h);glBindRenderbuffer(0x8d41,0);
   }
   for(auto& l:layer){
    PostFX::destroy(l);l=PostFX::allocate(w,h);
    if(depth)glFramebufferRenderbuffer(0x8d40,0x8d00,0x8d41,depth);
    check(glCheckFramebufferStatus(0x8d40)==0x8cd5,"R4 framebuffer");
    glClearColor(0,0,0,0);glClear(0x4000);
   }
  }
  auto setup=[&](U p){
   PostFX::pass(p,layer[1-side]);
   glUniform4f(glGetUniformLocation(p,"frame"),float(w)/h,t,phase,dt);
   glUniform4f(glGetUniformLocation(p,"audio"),lo,mid,hi,cold?1:0);
   glUniform1i(glGetUniformLocation(p,"id"),mode);
   PostFX::bind(p,"art",1,tex);
  };
  if(mode==28){
   // Render far to near. Each layer refracts the completed layers behind it.
   float travel=phase*.79f;
   int base=int(std::floor(travel/3.6f));
   for(int layerNo=5;layerNo>=0;--layerNo){
    setup(field);
    PostFX::bind(field,"prev",0,layer[side].tex);
    glUniform4f(glGetUniformLocation(field,"plane"),float(base+layerNo),
                3.6f*(base+layerNo+1)-travel,layerNo==5?1.f:0.f,float(h));
    PostFX::quad();
    side=1-side;
   }
  }else{
   setup(field);PostFX::bind(field,"prev",0,layer[side].tex);PostFX::quad();
   setup(mesh);glEnable(0xbe2);glBlendFunc(1,0x303);
   geometry(audio);glDisable(0xbe2);
   side=1-side;
  }
  PostFX::pass(resolve,{post.enabled?post.scene.fb:0,0,w,h});
  PostFX::bind(resolve,"light",0,layer[side].tex);
  glUniform1i(glGetUniformLocation(resolve,"hdr"),post.enabled);
  PostFX::quad();glUseProgram(0);
  for(int i=1;i>=0;i--){glActiveTexture(0x84c0+i);glBindTexture(0xde1,0);}
  glDepthMask(1);
 }
};
}
