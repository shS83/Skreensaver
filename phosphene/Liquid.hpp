#pragma once
namespace preview {
// The history contains linear HDR light, before tone mapping, bloom and labels.
struct Liquid {
 PostFX::Layer history[2]{};
 U warp=0, silk=0, resolve=0;
 int read=0;
 float time=0, travel=0, low=0, mid=0, high=0;
 ~Liquid(){
  for(auto& l:history) PostFX::destroy(l);
  for(auto id:{warp,silk,resolve}) if(id)glDeleteProgram(id);
 }
 void init(){
  auto dir=std::filesystem::canonical("/proc/self/exe").parent_path();
  Programs loader;
  auto link=[&](const char* vs,const char* fs){
   U v=loader.compile(dir/vs,0x8b31), f=loader.compile(dir/fs,0x8b30);
   U id=glCreateProgram();glAttachShader(id,v);glAttachShader(id,f);
   glLinkProgram(id);glDeleteShader(v);glDeleteShader(f);
   int ok=0;glGetProgramiv(id,0x8b82,&ok);
   if(!ok){
    char msg[2048]={};glGetProgramInfoLog(id,sizeof msg,nullptr,msg);
    glDeleteProgram(id);throw std::runtime_error(std::string(fs)+msg);
   }
   return id;
  };
  warp=link("PostFX.vert","Advection.frag");
  silk=link("Liquid.vert","Liquid.frag");
  resolve=link("PostFX.vert","Resolve.frag");
 }
 void draw(int w,int h,float dt,const Spectrum& fft,const PostFX& post){
  auto envelope=[&](float& value,int begin,int end){
   float peak=*std::max_element(fft.bands.begin()+begin,fft.bands.begin()+end);
   value+=(peak-value)*(1-std::exp(-dt*(peak>value?26:6)));
  };
  envelope(low,0,3);envelope(mid,3,10);envelope(high,10,16);
  time+=dt; travel+=dt*(.84f+1.35f*low);
  glActiveTexture(0x84c0);
  glDisable(0xb71);glDisable(0xbe2);glDisable(0xc11);glDisable(0xb44);
  glDepthMask(0);
  bool reset=history[0].w!=w||history[0].h!=h;
  if(reset){
   for(auto& layer:history){
    PostFX::destroy(layer);layer=PostFX::allocate(w,h);
    glClearColor(0,0,0,0);glClear(0x4000);
   }
  }
  auto setup=[&](U p){
   PostFX::pass(p,history[1-read]);
   glUniform4f(glGetUniformLocation(p,"frame"),float(w)/h,time,travel,dt);
   glUniform4f(glGetUniformLocation(p,"audio"),low,mid,high,reset?1.f:0.f);
  };
  setup(warp);PostFX::bind(warp,"previous",0,history[read].tex);PostFX::quad();
  setup(silk);
  glEnable(0xbe2);glBlendFunc(1,1);
  // A continuous tube with its seam at exactly one revolution.
  constexpr int rings=112,sides=128;
  for(int j=0;j<rings;++j){
   glBegin(5);
   for(int i=0;i<=sides;++i)for(int k=0;k<2;++k){
    float p[]={float(i)/sides,float(j+k)/rings,0};
    glVertex3fv(p);
   }
   glEnd();
  }
  glDisable(0xbe2);read=1-read;
  PostFX::pass(resolve,{post.enabled?post.scene.fb:0,0,w,h});
  PostFX::bind(resolve,"light",0,history[read].tex);
  glUniform1i(glGetUniformLocation(resolve,"hdr"),post.enabled);
  PostFX::quad();
  glUseProgram(0);glBindTexture(0xde1,0);glDepthMask(1);
 }
};
}
