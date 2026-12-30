#pragma once
namespace preview {
extern "C" void glUniform4fv(int,int,const float*);

struct TrueRay {
 U program=0;
 int balls=-1,view=-1,tint=-1,flight=-1;
 float time=0,bass=0,theme=0;
 void init(const std::string& scheme){
  if(scheme=="true_raytrace_aurora")theme=1;
  else if(scheme=="true_raytrace_solar")theme=2;
  else if(scheme!="true_raytrace_violet")throw std::runtime_error("unknown True Raytrace scheme");
  const auto dir=std::filesystem::canonical("/proc/self/exe").parent_path();
  Programs loader;
  U vs=loader.compile(dir/"TrueRay.vert",0x8b31);
  U fs=loader.compile(dir/"TrueRay.frag",0x8b30);
  program=glCreateProgram();glAttachShader(program,vs);glAttachShader(program,fs);
  glLinkProgram(program);glDeleteShader(vs);glDeleteShader(fs);
  int ok=0;glGetProgramiv(program,0x8b82,&ok);
  if(!ok){
   char log[2048]={};glGetProgramInfoLog(program,sizeof(log),nullptr,log);
   throw std::runtime_error(std::string("True Raytrace link: ")+log);
  }
  balls=glGetUniformLocation(program,"sphere[0]");
  view=glGetUniformLocation(program,"view");
  flight=glGetUniformLocation(program,"flight");
  tint=glGetUniformLocation(program,"theme");
  check(balls>=0&&view>=0&&tint>=0,"True Raytrace uniforms");
 }
 void draw(int w,int h,float dt,const Spectrum& fft,float clock,bool hdr=false){
  if(w<=0||h<=0)return;
  time+=dt;
  float low=std::max({fft.bands[0],fft.bands[1],fft.bands[2]});
  bass+=(low-bass)*(1-std::exp(-dt*(low>bass?30.f:7.f)));
  float xyzr[19*4]={};
  float radius=1.38f+.25f*bass;
  xyzr[1]=radius+.45f+.24f*std::sin(time*1.3f)+.72f*bass;
  xyzr[3]=radius;
  for(int i=1;i<=18;i++){
   bool inner=i<=6;
   int j=inner?i-1:i-7;
   float a=6.2831853f*j/(inner?6:12)+time*(inner?.18f:-.097f)+.28f;
   float d=inner?2.75f:4.85f;
   float energy=fft.bands[2+j];
   float r=(inner?.72f:.49f)+energy*.16f;
   float lift=.5f+.5f*std::sin(time*(inner?1.5f:1.1f)+j*2.39f);
   xyzr[4*i]=d*std::cos(a);
   xyzr[4*i+1]=r+.035f+lift*(inner?.65f:1.4f)+energy*.8f+bass*lift*.5f;
   xyzr[4*i+2]=d*std::sin(a);
   xyzr[4*i+3]=r;
  }
  glDisable(0xb71);glDisable(0xbe2);glUseProgram(program);
  glUniform4fv(balls,19,xyzr);glUniform4f(view,float(w),float(h),time,bass);
  glUniform1f(glGetUniformLocation(program,"hdrOutput"),hdr?1.f:0.f);glUniform1f(tint,theme);glUniform1f(flight,clock);
  const float quad[][3]={{-1,-1,0},{1,-1,0},{1,1,0},{-1,1,0}};
  glBegin(7);for(auto& p:quad)glVertex3fv(p);glEnd();glUseProgram(0);
  check(!glGetError(),"True Raytrace draw");
 }
};
}
