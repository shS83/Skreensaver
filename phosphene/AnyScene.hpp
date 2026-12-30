// Generic player: draws whatever a scene asks for. ./any-scene <local-r5> <name> [--demo] [--frames N] [--snapshot]
#include <chrono>
#include <thread>
#include "Spectrum.hpp"
#include <set>
#include <regex>
#include "Window.hpp"
#include "Monitor.hpp"
extern "C" {
void glDepthMask(unsigned char);
int glGetUniformLocation(unsigned,const char*);
void glUniform1f(int,float);
void glUniform2f(int,float,float);
void glUniform4f(int,float,float,float,float);
}
#include "TrueRay.hpp"
#include "Flight.hpp"
#include "PostFX.hpp"
#include "Liquid.hpp"
#include "R4.hpp"
struct PlayerSession {
 Window window;
 preview::PostFX post;
 Monitor audio;
 Spectrum fft;
 bool initialized=false, demo=false;
 float phase=0;
 void init(bool fullscreen,bool uncapped,bool postEnabled,bool requestedDemo){
  if(initialized)return;
  window.init(fullscreen,false);window.cap165=!uncapped;
  post.enabled=postEnabled;if(post.enabled)post.init();
  demo=requestedDemo;
  if(!demo)try{audio.open("");}catch(const std::exception& e){std::cerr<<e.what()<<'\n';demo=true;}
  initialized=true;
 }
};
int playScene(int argc,char** argv,PlayerSession& session){try{
 using namespace preview;
 if(argc<3)throw std::runtime_error("usage: any-scene <local-r5> <scene> [--demo] [--frames N] [--snapshot]");
 const std::filesystem::path root=argv[1];const std::string name=argv[2];
 bool postEnabled=true; bool demo=false,snapshot=false,fullscreen=false,uncapped=false,cycle=false; double seconds=0;std::string scheme;long limit=0,frames=0;
 for(int i=3;i<argc;++i){std::string a=argv[i];
  if(a=="--no-hdr")postEnabled=false;else if(a=="--demo")demo=true;else if(a=="--snapshot")snapshot=true;
  else if(a=="--fullscreen")fullscreen=true;else if(a=="--uncapped")uncapped=true;else if(a=="--cycle")cycle=true;else if(a=="--seconds"&&i+1<argc)seconds=std::stod(argv[++i]);
  else if(a=="--scheme"&&i+1<argc)scheme=argv[++i];
  else if(a=="--frames"&&i+1<argc)limit=std::stol(argv[++i]);else throw std::runtime_error("unknown option "+a);}
 if(name=="raytrace"&&scheme.empty())scheme="raytrace_purpleballs";
 const int rid=R4::find(name);
 const bool retro=rid>=0;
 const bool liquid=name=="liquid_genesis";
 const bool nativeRay=name=="true_raytrace";
 if(nativeRay&&scheme.empty())scheme="true_raytrace_violet";
 session.init(fullscreen,uncapped,postEnabled,demo);
 auto& window=session.window;auto& post=session.post;auto& audio=session.audio;auto& fft=session.fft;auto& phase=session.phase;
 if(retro)scheme=R4::scenes[rid].title;
 window.change=window.presetChange=0;
 SDL_SetWindowTitle(window.win,liquid?"Phosphene 0.1.30 | Liquid Genesis":("Phosphene 0.1.30 | "+name+" | "+scheme).c_str());

 VM vm;vm.live=true;vm.anyScene=true;vm.assetRoot=root;
 Flight flight(name);
 const float pullback=name=="metaball"?PostFX::setting("METABALL_PULLBACK",5.f,0.f,500.f):0.f;
 if(flight.flock||flight.tunnel||name=="metaflow"||name=="raytrace")
  vm.onLookAt=[&](auto& eye,auto& target,auto& up){flight.look(eye,target,up);};
 TrueRay ray;
 std::map<Word,U> images,programs;
 struct Cleanup {
  VM& vm; TrueRay& ray; std::map<Word,U>& images;std::map<Word,U>& programs;
  ~Cleanup(){
   glUseProgram(0);glBindFramebuffer(0x8d40,0);
   for(auto [id,t]:images)if(t)glDeleteTextures(1,&t);
   for(auto [id,p]:programs)if(p)glDeleteProgram(p);
   if(ray.program)glDeleteProgram(ray.program);
   auto release=[](Renderer::Target t){glDeleteFramebuffers(1,&t.fb);glDeleteTextures(1,&t.tex);glDeleteRenderbuffers(1,&t.depth);};
   for(auto [id,t]:vm.gl.targets)if(id)release(t);
   for(auto t:vm.gl.spare)release(t);
   glActiveTexture(0x84c0);glDepthMask(1);
   glPopAttrib();
  }
 };
 glPushAttrib(0xfffff);
 Cleanup cleanup{vm,ray,images,programs};
 R4 r4;
 Liquid genesis;
 if(retro)r4.init(rid);
 else if(liquid)genesis.init();
 else if(nativeRay)ray.init(scheme);
 else{
 std::ifstream in(root/"scenes/bin"/(name+".pur3s"),std::ios::binary|std::ios::ate);
 if(!in)throw std::runtime_error("cannot open scene "+name);
 const auto size=in.tellg();
 if(size<8||size>16000000||size%8)throw std::runtime_error("bad scene size");
 vm.code.resize(size/4);in.seekg(0);in.read(reinterpret_cast<char*>(vm.code.data()),size);vm.symbols();
 }

 std::map<Word,std::map<std::string,std::vector<float>>> uniforms;
 std::set<std::string> warned;
 auto warn=[&](const std::string& s){if(warned.insert(s).second)std::cerr<<"[any] "<<s<<'\n';};
 vm.onTexLoad=[&](const std::string& ref,Word h){
  std::string path=ref;
  if(path.starts_with("xml://")&&vm.preset.contains(path.substr(6)))path=vm.preset.at(path.substr(6));
  using Filter=TunnelMaterial::Filter;
  Filter filter=Filter::None;
  if(name=="raytrace"){
   for(auto [suffix,kind]:{std::pair{";hue(-1);",Filter::Hue},std::pair{";grey();",Filter::Grey}}){
    if(path.ends_with(suffix)){path.resize(path.size()-std::string(suffix).size());filter=kind;break;}
   }
  }
  for(auto p:{root/path,root/"tex"/path,root/"data"/path})
   if(std::filesystem::is_regular_file(p)){
    try{
     bool sky=p.filename().string().starts_with("skybox");
     // vDualParaboloid already maps upward normals to the first image row.
     bool light=name=="raytrace"&&vm.preset.contains("Lighting")&&path==vm.preset.at("Lighting");
     if(images.contains(h)){glDeleteTextures(1,&images[h]);images.erase(h);}
     images[h]=TunnelMaterial::image(p.string(),!sky&&!light,name=="raytrace",filter);
     if(sky||light){
      glTexParameteri(0xde1,0x2802,0x812f);
      glTexParameteri(0xde1,0x2803,0x812f);
      if(sky)glTexParameteri(0xde1,0x2801,0x2601);
     }
    }catch(const std::exception& e){warn(e.what());}
    return;
   }
  warn("missing texture "+path);
 };
 vm.onFloatTexture=[&](Word id,Word w,Word h,const std::vector<float>& pixels){
  U tex=0;glGenTextures(1,&tex);glBindTexture(0xde1,tex);
  glTexImage2D(0xde1,0,0x8818,w,h,0,0x1909,0x1406,pixels.data());
  for(U key:{0x2800u,0x2801u})glTexParameteri(0xde1,key,0x2601);
  for(U key:{0x2802u,0x2803u})glTexParameteri(0xde1,key,0x812f);
  if(U e=glGetError()){glDeleteTextures(1,&tex);throw std::runtime_error("float texture GL error "+std::to_string(e));}
  if(images.contains(id))glDeleteTextures(1,&images[id]);
  images[id]=tex;
 };
 vm.onTexDestroy=[&](Word id){if(auto it=images.find(id);it!=images.end()){glDeleteTextures(1,&it->second);images.erase(it);}};
 vm.onUniform=[&](const std::string& n,std::vector<float> v){uniforms[vm.shader][n]=std::move(v);};
 auto program=[&](Word id)->U{
  if(!id)return 0;
  if(auto it=programs.find(id);it!=programs.end())return it->second;
  U prog=0;
  try{
   Programs c;const auto& [vs,fs]=vm.shaders.at(id);
   U v=c.compile(root/"shaders"/vs,0x8b31),f=c.compile(root/"shaders"/fs,0x8b30);
   prog=glCreateProgram();glAttachShader(prog,v);glAttachShader(prog,f);glLinkProgram(prog);glDeleteShader(v);glDeleteShader(f);
   int ok=0;glGetProgramiv(prog,0x8b82,&ok);if(!ok){glDeleteProgram(prog);prog=0;warn("shader link failed: "+fs);}
  }catch(const std::exception& e){warn(e.what());}
  return programs[id]=prog;
 };
 vm.onDraw=[&](Word id,Word mode,Word first,Word count){
  const auto& b=vm.buffers.at(id);
  const int stride=b.type==1?5:b.type==2?6:b.type==3?8:b.type==4?12:b.type==5?15:0;
  if(!stride){warn("vertex type "+std::to_string(b.type)+" not drawn");return;}
  if(mode!=3&&mode!=4){warn("draw mode "+std::to_string(mode)+" not drawn");return;}
  if(b.locked||!b.address||first>b.count||count>b.count-first)throw std::runtime_error("draw range");
  const auto& words=vm.heap.at(b.address);
  auto get=[&](Word k,Word d){auto it=vm.state.find(k);return it==vm.state.end()?d:it->second;};
  // PUR3 state: 200 depth test, 201 depth write, 203/204 blend, 205 ABGR colour.
  get(200,1)?glEnable(0xb71):glDisable(0xb71);
  glDepthMask(get(201,1)!=0);
  auto factor=[&](Word f)->U{if(f<2)return f;if(f==100)return 0x302;if(f==101)return 0x303;warn("blend factor "+std::to_string(f));return 1;};
  glEnable(0xbe2);glBlendFunc(factor(get(203,1)),factor(get(204,0)));
  const Word c=get(205,0xffffffffu);
  glColor4f((c&255)/255.f,(c>>8&255)/255.f,(c>>16&255)/255.f,(c>>24)/255.f);
  auto projection=vm.matrix;
  if(projection[11]==-1.f){
   float widthFactor=name=="biotunnel2"?.52f:name=="tex_tunnel"?.65f:
                     name=="raytrace"?.70f:flight.tunnel?.83f:1.f;
   projection[0]*=widthFactor;projection[5]*=widthFactor;
  }
  glMatrixMode(0x1701);glLoadMatrixf(projection.data());
  auto model=vm.modelView;
  // Move the eye backwards in view space, keeping screen-space passes fixed.
  if(pullback && projection[11]==-1.f)model[14]-=pullback;
  if(name=="metaflow"&&b.type==2&&count){
   // Track the actual N3V3 surface. Its centre drifts away from the
   // centre of the volume. Reuse the same view for all explosion passes.
   if(!vm.surface.empty()){
    std::array<float,3> centre{};
    for(const auto& v:vm.surface)for(int j=0;j<3;j++)centre[j]+=v[j+3];
    for(auto& c:centre)c/=vm.surface.size();
    float distance=182.f+16.f*std::cos(.68f*float(flight.clock))+52.f*std::exp(-float(flight.clock));
    for(int i=0;i<3;i++){
     model[12+i]=i==2?-distance:0;
     for(int j=0;j<3;j++)model[12+i]-=model[i+4*j]*centre[j];
    }
   }
  }
  glMatrixMode(0x1700);glLoadMatrixf(model.data());
  for(unsigned unit=0;unit<vm.bound.size();++unit){
   glActiveTexture(0x84c0+unit);const Word t=vm.bound[unit];U tex=0;
   if(images.contains(t))tex=images[t];else if(vm.gl.targets.contains(t)&&t)tex=vm.gl.targets.at(t).tex;
   glBindTexture(0xde1,tex);if(tex)glEnable(0xde1);else glDisable(0xde1);
  }glActiveTexture(0x84c0);
  const U prog=program(vm.shader);glUseProgram(prog);
  // Without an explicit binding both samplers read the edge buffer on unit 0.
  if(prog){for(auto [n,u]:std::initializer_list<std::pair<const char*,int>>{{"tex",0},{"tex_dp",0},{"tex_env",1},{"texa",0},{"texb",1},{"texc",2},{"texd",3},{"flowmap",1},{"colormap",1},{"warp",1},{"bump",1},{"tex1",0},{"tex2",1},{"tex3",2}})glUniform1i(glGetUniformLocation(prog,n),u);}
  if(prog){
   const auto& target=vm.gl.targets.at(vm.gl.active);
   glUniform2f(glGetUniformLocation(prog,"step"),1.f/target.w,1.f/target.h);
  }
  if(prog)for(const auto& [n,v]:uniforms[vm.shader]){
   const int loc=glGetUniformLocation(prog,n.c_str());
   if(v.size()==1)glUniform1f(loc,v[0]);else if(v.size()==2)glUniform2f(loc,v[0],v[1]);else if(v.size()==4)glUniform4f(loc,v[0],v[1],v[2],v[3]);
  }
  glBegin(mode==4?7:4);
  for(Word i=first;i<first+count;++i){
   float p[15];for(int j=0;j<stride;++j)p[j]=std::bit_cast<float>(words.at(size_t(i)*stride+j));
   if(stride!=6)glTexCoord2fv(p);
   if(stride==15){glMultiTexCoord3fv(0x84c1,p+3);glMultiTexCoord3fv(0x84c2,p+6);}
   if(stride==12)glColor4f(p[2],p[3],p[4],p[5]);
   if(stride>=6)glNormal3fv(p+stride-6);
   glVertex3fv(p+stride-3);
  }
  glEnd();glUseProgram(0);
  if(U e=glGetError())warn("GL error "+std::to_string(e));
 };
 if(!retro&&!liquid&&!nativeRay&&!scheme.empty()){
  auto xml=root/"scenes"/(name+".xml"); if(!std::filesystem::exists(xml))xml=root/"scenes"/(name+"_morphyre.xml");
  std::ifstream x(xml);std::stringstream t;t<<x.rdbuf();const std::string all=t.str();
  auto from=all.find("<Scene id=\""+scheme+"\"");if(from==std::string::npos)throw std::runtime_error("no such scheme "+scheme);
  const std::string block=all.substr(from,all.find("</Scene>",from)-from);
  const std::regex tag("<([A-Za-z0-9_]+)>([^<]+)</");
  for(std::sregex_iterator i(block.begin(),block.end(),tag),e;i!=e;++i)vm.preset[(*i)[1]]=(*i)[2];
 }
 if(name=="your_logo"){
  vm.preset["Model"]="phosphene.t2n3v3";
  vm.logoModel=playerResources()/"phosphene.t2n3v3";
 }
 // Keep the foreground and its coloured mask on black. A background-only
 // preset still needs its colour map to have anything to display.
 // PUR3_FLOW=black or map overrides the choice for all BG_FLOW presets.
 if(vm.preset.contains("BgType")&&vm.preset.at("BgType")=="BG_FLOW"){
  const char* setting=std::getenv("PUR3_FLOW");
  std::string flow=setting?setting:"auto";
  if(flow=="black"||(flow!="map"&&name!="background"&&name!="biotunnel2")){
   vm.preset["BgType"]="BG_NONE";
   vm.preset["BgColour"]="0xFF000000";
  }else if(vm.preset["BgTexture"]=="1.png;hue(-1);"){
   // The optional R5 hue filter is not implemented. Load the base palette.
   vm.preset["BgTexture"]="1.png";
  }
 }
 int w=1280,h=720;vm.state[209]=w;vm.state[210]=h;
 if(!retro&&!liquid&&!nativeRay){vm.initialize();vm.run(vm.exports.at("V init()"));}
 demo=session.demo;
 auto last=std::chrono::steady_clock::now();
 window.playerControls=true;
 auto started=last;
 while(window.events()&&(!limit||frames<limit)){
  if(cycle&&window.change)return window.change>0?10:11;
  if(cycle&&window.presetChange)return window.presetChange>0?12:13;
  auto frameStart=Window::Clock::now();
  if(window.hold || window.holdAt>started)started=frameStart;
  if(seconds>0&&std::chrono::duration<double>(frameStart-started).count()>=seconds)return 10;
  SDL_GL_GetDrawableSize(window.win,&w,&h);
  if(w<2||h<2){SDL_Delay(16);continue;}
  vm.gl.resize(w,h);post.begin(vm.gl,w,h);vm.state[209]=w;vm.state[210]=h;
  const auto now=std::chrono::steady_clock::now();
  const double elapsed=std::chrono::duration<double>(now-last).count();last=now;
  vm.dt=((retro||liquid||name=="metaball")&&demo&&snapshot)?1.f/60:std::clamp(float(elapsed),.0001f,.1f);
  if(demo&&(retro||nativeRay||liquid)){
   phase+=vm.dt;
   float pulse=std::exp(-8.f*std::fmod(phase,.5f));
   for(size_t i=0;i<vm.samples.size();i++)
    vm.samples[i]=pulse*.65f*std::sin(.00982f*i)+.055f*std::sin(.08f*i+phase)
     +((liquid||retro)?.09f*std::exp(-13.f*std::fmod(phase+.125f,.25f))*std::sin(.78f*i):0.f);
  }else if(demo){phase+=vm.dt;for(size_t i=0;i<vm.samples.size();++i)vm.samples[i]=.5f*std::sin(.055f*i+phase*4);audio.peak=.6f;}
  else try{audio.poll(vm.samples,1,elapsed);}catch(const std::exception& e){warn(e.what());demo=session.demo=true;}
  if(retro&&demo){
   for(int i=0;i<4096;i++){
    audio.stereo[0][i]=vm.samples[i]+.16f*std::sin(.057f*i+phase*6);
    audio.stereo[1][i]=vm.samples[i]+.19f*std::sin(.092f*i-phase*5);
   }
   audio.pos=0;
  }
  vm.level=audio.peak;audio.peak=0;vm.motion=vm.level;fft.update(vm.samples,vm.spectrum,vm.dt);
  glDepthMask(1);glClearColor(0,0,0,1);glClear(0x4100);
  vm.travelRate=flight.update(elapsed,std::max({fft.bands[0],fft.bands[1],fft.bands[2]}));
  if(retro)r4.draw(w,h,vm.dt,fft,audio,post);
  else if(liquid)genesis.draw(w,h,vm.dt,fft,post);
  else if(nativeRay)ray.draw(w,h,vm.dt,fft,float(flight.clock),post.enabled);
  else{
   flight.rendering=false;
   // A SuperTunnel step can retire only one section. Split slow frames
   // so its wrapped section index never stalls or skips a joint.
   float frameDt=vm.dt;
   int steps=flight.substeps(frameDt,vm.travelRate);
   vm.dt=frameDt/steps;
   if(vm.exports.contains("V step()"))for(int i=0;i<steps;i++)vm.run(vm.exports.at("V step()"));
   vm.dt=frameDt;
   flight.rendering=true;
   if(vm.exports.contains("V render()"))vm.run(vm.exports.at("V render()"));
  }
  post.finish(vm.gl,std::max({fft.bands[0],fft.bands[1],fft.bands[2]}),vm.dt);
  const auto opacity=[&](Window::Clock::time_point since,float duration,float fade){
   if(since==Window::Clock::time_point{})return 0.f;
   float age=std::chrono::duration<float>(frameStart-since).count();
   return std::clamp((duration-age)/fade,0.f,1.f);
  };
  float top=8.f*std::max(2,(h+180)/360);
  if(window.showName)
   top=presetLabel(w,h,{retro?R4::scenes[rid].title:liquid?"LIQUID GENESIS":(scheme.empty()?name:scheme)},top);
  if(float alpha=opacity(window.holdAt,2.2f,.7f))
   top=presetLabel(w,h,{window.hold?"HOLD - ON":"HOLD - OFF"},top,alpha);
  if(float alpha=opacity(window.helpAt,6.5f,1.f))
   presetLabel(w,h,{"LEFT / RIGHT   BROWSE SCENES","UP / DOWN   BROWSE VARIANTS",
    window.hold?"H   TOGGLE HOLD (ON)":"H   TOGGLE HOLD (OFF)",
    "N   SHOW OR HIDE PRESET NAME",window.cap165?"V   165 FPS LIMIT (ON)":"V   165 FPS LIMIT (OFF)",
    "F1   SHOW SHORTCUTS","F11   TOGGLE FULLSCREEN","ESC   CLOSE PREVIEW"},top,alpha);
  ++frames;
  if(snapshot&&frames==(limit?limit:30)){std::filesystem::create_directories("captures");vm.gl.save(("captures/"+name+".ppm").c_str());}
  SDL_GL_SwapWindow(window.win);
  if(window.cap165)std::this_thread::sleep_until(frameStart+std::chrono::microseconds(6061));
 }
 std::cout<<name<<": "<<frames<<" frames, "<<warned.size()<<" warnings\n";
 return 0;
}catch(const std::exception& e){std::cerr<<"any-scene: "<<e.what()<<'\n';return 1;}}

int main(int argc,char** argv){
#ifdef _WIN32
 WindowsApartment apartment;
#endif
 PlayerSession session;
 if(argc<4||std::string(argv[2])!="--playlist")return playScene(argc,argv,session);
 struct Entry{std::string name;std::vector<std::string> schemes;};
 std::vector<Entry> rows;
 std::ifstream in(argv[3]);std::string line;
 while(std::getline(in,line)){
  std::stringstream ss(line);Entry e;std::getline(ss,e.name,'\t');std::string scheme;
  while(std::getline(ss,scheme,'\t'))e.schemes.push_back(scheme);
  if(e.schemes.empty())e.schemes.push_back("");
  if(!e.name.empty())rows.push_back(std::move(e));
 }
 if(rows.empty()){std::cerr<<"No visible scenes\n";return 1;}
 size_t i=0,variant=0,failures=0;
 if(const char* start=std::getenv("START_SCENE"))for(size_t j=0;j<rows.size();++j)if(rows[j].name==start){i=j;break;}
 auto randomVariant=[&](){variant=std::rand()%rows[i].schemes.size();};
 std::srand(unsigned(std::chrono::steady_clock::now().time_since_epoch().count()));randomVariant();
 while(true){
  auto& e=rows[i];
  std::vector<std::string> args{argv[0],argv[1],e.name};
  if(!e.schemes[variant].empty()){args.push_back("--scheme");args.push_back(e.schemes[variant]);}
  for(int j=4;j<argc;++j)args.push_back(argv[j]);
  std::vector<char*> av;for(auto& a:args)av.push_back(a.data());av.push_back(nullptr);
  std::cerr<<"[scene] "<<e.name<<" / "<<e.schemes[variant]<<'\n';
  int rc=playScene(int(args.size()),av.data(),session);
  if(!session.initialized)return rc;
  // Some R5 backdrop scripts use VM instructions we do not implement.
  // Keep the logo visible without changing the order of the variants.
  if(rc==1 && e.name=="your_logo" && e.schemes[variant]!="your_logo_scheme53"){
   std::cerr<<"[scene] retrying Your Logo with your_logo_scheme53\n";
   std::vector<std::string> retry{argv[0],argv[1],e.name,"--scheme","your_logo_scheme53"};
   for(int j=4;j<argc;++j)retry.push_back(argv[j]);
   av.clear();for(auto& a:retry)av.push_back(a.data());av.push_back(nullptr);
   rc=playScene(int(retry.size()),av.data(),session);
  }
  if(rc==0)return 0;
  if(rc>=10&&rc<=13)failures=0;
  if(rc==12||rc==13){auto n=e.schemes.size();variant=(variant+n+(rc==12?1:n-1))%n;continue;}
  if(rc!=10&&rc!=11){if(++failures>=rows.size()){std::cerr<<"All scenes failed consecutively\n";return 1;}}
  i=(i+rows.size()+(rc==11?rows.size()-1:1))%rows.size();randomVariant();
 }
}
