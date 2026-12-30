#pragma once
namespace preview {
extern "C" void glDeleteProgram(U);
extern "C" void glClampColor(U,U);
struct PostFX {
 static constexpr float BLOOM_INTENSITY=.65f, BLOOM_THRESHOLD=1.f, BLOOM_RADIUS=1.25f, GLOW_AUDIO_STRENGTH=.35f, EXPOSURE=1.f;
 bool enabled=true; float intensity=BLOOM_INTENSITY,threshold=BLOOM_THRESHOLD,radius=BLOOM_RADIUS,exposure=EXPOSURE,audioStrength=GLOW_AUDIO_STRENGTH,energy=0;
 Renderer::Target scene{}; struct Layer{U fb=0,tex=0;int w=0,h=0;};
 std::array<Layer,3> levels{},scratch{}; U extract=0,blur=0,combine=0;
 static float setting(const char* key,float def,float lo,float hi){const char* s=std::getenv(key);if(!s)return def;float v=std::stof(s);if(!std::isfinite(v)||v<lo||v>hi)throw std::runtime_error(std::string("Invalid ")+key);return v;}
 void init(){
  intensity=setting("BLOOM_INTENSITY",intensity,0,4);threshold=setting("BLOOM_THRESHOLD",threshold,0,4);radius=setting("BLOOM_RADIUS",radius,.1,4);exposure=setting("EXPOSURE",exposure,.1,4);audioStrength=setting("GLOW_AUDIO_STRENGTH",audioStrength,0,4);
  auto dir=std::filesystem::canonical("/proc/self/exe").parent_path(); Programs p;
  auto link=[&](const char* file){U v=p.compile(dir/"PostFX.vert",0x8b31),f=p.compile(dir/file,0x8b30),id=glCreateProgram();glAttachShader(id,v);glAttachShader(id,f);glLinkProgram(id);glDeleteShader(v);glDeleteShader(f);int ok=0;glGetProgramiv(id,0x8b82,&ok);if(!ok){char log[2048]={};glGetProgramInfoLog(id,sizeof log,nullptr,log);glDeleteProgram(id);throw std::runtime_error(log);}return id;};
  extract=link("BloomExtract.frag");blur=link("BloomBlur.frag");combine=link("HDRCombine.frag");
 }
 static void destroy(Layer& l){glDeleteFramebuffers(1,&l.fb);glDeleteTextures(1,&l.tex);l={};}
 void release(){glDeleteFramebuffers(1,&scene.fb);glDeleteTextures(1,&scene.tex);glDeleteRenderbuffers(1,&scene.depth);scene={};for(auto& l:levels)destroy(l);for(auto& l:scratch)destroy(l);}
 ~PostFX(){release();for(U p:{extract,blur,combine})if(p)glDeleteProgram(p);}
 static Layer allocate(int w,int h){Layer l{};l.w=w;l.h=h;glGenTextures(1,&l.tex);glBindTexture(0xde1,l.tex);glTexImage2D(0xde1,0,0x881a,w,h,0,0x1908,0x1406,nullptr);for(U k:{0x2800u,0x2801u})glTexParameteri(0xde1,k,0x2601);for(U k:{0x2802u,0x2803u})glTexParameteri(0xde1,k,0x812f);glGenFramebuffers(1,&l.fb);glBindFramebuffer(0x8d40,l.fb);glFramebufferTexture2D(0x8d40,0x8ce0,0xde1,l.tex,0);if(glCheckFramebufferStatus(0x8d40)!=0x8cd5){destroy(l);throw std::runtime_error("HDR framebuffer incomplete");}return l;}
 void begin(Renderer& r,int w,int h){
  if(!enabled){r.targets.at(0)={0,0,0,w,h};r.select(0);return;}
  if(!scene.fb||scene.w!=w||scene.h!=h){release();glActiveTexture(0x84c0);auto l=allocate(w,h);scene={l.fb,l.tex,0,w,h};glGenRenderbuffers(1,&scene.depth);glBindRenderbuffer(0x8d41,scene.depth);glRenderbufferStorage(0x8d41,0x81a6,w,h);glFramebufferRenderbuffer(0x8d40,0x8d00,0x8d41,scene.depth);check(glCheckFramebufferStatus(0x8d40)==0x8cd5,"HDR depth framebuffer");glBindRenderbuffer(0x8d41,0);for(int i=0;i<3;i++){int a=std::max(1,w>>(i+1)),b=std::max(1,h>>(i+1));levels[i]=allocate(a,b);scratch[i]=allocate(a,b);}}
  r.targets.at(0)=scene;r.select(0);
 }
 static void bind(U p,const char* n,int unit,U tex){glActiveTexture(0x84c0+unit);glBindTexture(0xde1,tex);glUniform1i(glGetUniformLocation(p,n),unit);}
 static void quad(){const float v[][3]={{-1,-1,0},{1,-1,0},{1,1,0},{-1,1,0}};glBegin(7);for(auto& p:v)glVertex3fv(p);glEnd();}
 static void pass(U p,const Layer& l){glBindFramebuffer(0x8d40,l.fb);glViewport(0,0,l.w,l.h);glUseProgram(p);}
 void finish(Renderer& r,float bass,float dt){if(!enabled)return;
  energy+=(bass-energy)*(1-std::exp(-dt*(bass>energy?22.f:5.f)));
  glDisable(0xb71);glDisable(0xbe2);glDisable(0xc11);glDisable(0xb44);glDepthMask(0);
  for(int i=0;i<3;i++){
   auto& l=levels[i];pass(extract,l);bind(extract,"source",0,i?levels[i-1].tex:scene.tex);glUniform2f(glGetUniformLocation(extract,"stepSize"),1.f/(i?levels[i-1].w:scene.w),1.f/(i?levels[i-1].h:scene.h));glUniform1f(glGetUniformLocation(extract,"threshold"),i?0.f:threshold);quad();
   pass(blur,scratch[i]);bind(blur,"source",0,l.tex);glUniform2f(glGetUniformLocation(blur,"direction"),radius/l.w,0);quad();
   pass(blur,l);bind(blur,"source",0,scratch[i].tex);glUniform2f(glGetUniformLocation(blur,"direction"),0,radius/l.h);quad();
  }
  pass(combine,{0,0,scene.w,scene.h});bind(combine,"scene",0,scene.tex);bind(combine,"bloom0",1,levels[0].tex);bind(combine,"bloom1",2,levels[1].tex);bind(combine,"bloom2",3,levels[2].tex);glUniform1f(glGetUniformLocation(combine,"strength"),intensity*(1+audioStrength*energy));glUniform1f(glGetUniformLocation(combine,"exposure"),exposure);quad();glUseProgram(0);
  for(int i=3;i>=0;i--){glActiveTexture(0x84c0+i);glBindTexture(0xde1,0);glDisable(0xde1);}glDepthMask(1);r.targets.at(0)={0,0,0,scene.w,scene.h};r.select(0);
 }
};
}
