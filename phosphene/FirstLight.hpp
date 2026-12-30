#pragma once
#include "Window.hpp"
#include "Monitor.hpp"
#include <chrono>
#include <thread>
#include "Spectrum.hpp"
#include "Presets.hpp"
int main(int argc,char** argv)try{
 std::cout<<std::unitbuf;
 std::cerr<<"[main] First Light 0.0.22\n";
 if(argc<2||std::string(argv[1])=="--help"){
  std::cout<<"first-light oscilloscope.pur3s [--tunnel | --spectrum | --flat | --thin] [--backdrop FILE] [--texture FILE] [--bump FILE] [--demo | --source NAME.monitor] [--gain 2] [--shaders DIR] [--fullscreen] [--vsync | --no-vsync] [--uncapped] [--frames N] [--no-hud] [--snapshot]\n";
  return argc<2?1:0;
 }
 bool demo=false,fullscreen=false,vsync=false,snapshot=false;
 int limit=0;
 float gain=2;
 std::string source,shaders,texture,bump,backdrop;
 bool tunnel=std::filesystem::path(argv[1]).filename()=="simple_tunnel.pur3s";
 int index=tunnel?1:0;
 if(std::filesystem::path(argv[1]).filename()=="cube_spectrum.pur3s")index=2;
 const char* names[]={"Oscilloscope","Simple Tunnel","Cube Spectrum / Cylinder","Cube Spectrum / Flat","Cube Spectrum / Thin","Trees (experimental)"};
 int modes[]={0,0,3,1,2,0};
 Spectrum fft;
 int switchEvery=0,presetStart=0;
 std::string presetFile;
 Window window;
 for(int i=2;i<argc;++i){
  std::string arg=argv[i];
  auto value=[&](){if(++i>=argc)throw std::runtime_error("Missing value for "+arg);return std::string(argv[i]);};
  if(arg=="--preset-index")presetFile=value();
  else if(arg=="--preset")presetStart=std::stoi(value());
  else if(arg=="--trees")index=5;
  else if(arg=="--tunnel")index=1;
  else if(arg=="--spectrum")index=2;
  else if(arg=="--flat")index=3;
  else if(arg=="--thin")index=4;
  else if(arg=="--switch-every"){switchEvery=std::stoi(value());if(switchEvery<1)throw std::runtime_error("switch interval");}
  else if(arg=="--backdrop")backdrop=value();
  else if(arg=="--texture")texture=value();
  else if(arg=="--bump")bump=value();
  else if(arg=="--demo")demo=true;
  else if(arg=="--fullscreen")fullscreen=true;
  else if(arg=="--snapshot")snapshot=true;
  else if(arg=="--no-vsync")vsync=false;
  else if(arg=="--vsync")vsync=true;
  else if(arg=="--uncapped")window.cap165=false;
  else if(arg=="--no-hud")window.hud=false;
  else if(arg=="--frames"){limit=std::stoi(value());if(limit<1)throw std::runtime_error("Invalid frame count");}
  else if(arg=="--gain"){gain=std::stof(value());if(!(gain>0&&gain<=100))throw std::runtime_error("Invalid gain");}
  else if(arg=="--shaders")shaders=value();
  else if(arg=="--source")source=value();
  else throw std::runtime_error("Unknown flag "+arg);
 }
 if(demo&&!source.empty())throw std::runtime_error("Choose --source or --demo");
 if(!bump.empty()&&(texture.empty()||shaders.empty()))throw std::runtime_error("--bump requires a texture and local shaders");
 Monitor audio;
 window.init(false,vsync);
 std::array<std::unique_ptr<VM>,6> scenes;
 auto activate=[&](int selected){
  bool isTunnel=selected==1,cubes=selected>=2&&selected<5,trees=selected==5;
  auto& slot=scenes[selected];
  if(!slot){
   auto path=std::filesystem::path(argv[1]).parent_path()/(trees?"trees.pur3s":cubes?"cube_spectrum.pur3s":isTunnel?"simple_tunnel.pur3s":"oscilloscope.pur3s");
   std::cerr<<"[scene] loading "<<path<<std::endl;
   std::ifstream in(path,std::ios::binary|std::ios::ate);
   const int words=trees?36138:cubes?38808:isTunnel?5888:32506;
   if(!in)throw std::runtime_error("Cannot open "+path.string());
   if(in.tellg()!=words*4)throw std::runtime_error("Incompatible "+path.string()+" expected "+std::to_string(words*4)+" bytes, found "+std::to_string(in.tellg()));
   slot=std::make_unique<VM>();
   auto& v=*slot;
   v.live=true;v.gl.trees=trees;v.hasBump=isTunnel&&!bump.empty();
   v.code.resize(words);in.seekg(0);
   if(!in.read(reinterpret_cast<char*>(v.code.data()),words*4))throw std::runtime_error("Scene read error");
   v.symbols();
   if(!trees&&(v.exports.at("V step()")!=size_t(cubes?31498:isTunnel?4862:29132)||v.exports.at("V render()")!=size_t(cubes?31976:isTunnel?4994:29530)))
    throw std::runtime_error("Unsupported scene build");
   std::cerr<<"[scene] VM init\n";
   if(cubes)v.prepareCube(modes[selected],path.parent_path().parent_path().parent_path()/"data/cube_flat.t2n3v3");
   v.initialize();v.run(v.exports.at("V init()"));
   if(!shaders.empty()){
    std::cerr<<"[scene] shaders "<<shaders<<std::endl;
    try{v.gl.programs.load(shaders,v.shaders);}
    catch(const std::runtime_error& e){
     if(isTunnel&&!bump.empty())throw;
     std::cerr<<"[scene] "<<e.what()<<". Using built-in shading.\n";
     v.gl.programs.ids.clear();
     (void)preview::glGetError();
    }
   }
   if(cubes){
    auto dir=path.parent_path().parent_path().parent_path()/"tex";
    auto file=backdrop.empty()?dir/(selected==3?"tunnel_rovastar3.jpg":"tunnel_rovastar2.jpg"):std::filesystem::path(backdrop);
    if(backdrop.empty()&&!std::filesystem::is_regular_file(file))file=dir/"tunnel_rovastar3.jpg";
    if(!backdrop.empty()||std::filesystem::is_regular_file(file)){
     try{
      v.gl.cubeWall=preview::TunnelMaterial::image(file.string());
      std::cout<<"Cube backdrop "<<file<<std::endl;
     }catch(const std::runtime_error& e){
      if(!backdrop.empty())throw;
      std::cerr<<e.what()<<". Using default backdrop.\n";
     }
    }
   }
   if(isTunnel)v.gl.tunnel.init(texture,bump);
  }
  slot->gl.select(0);
  std::cout<<"Scene "<<names[selected]<<std::endl;
 };
 std::string presetName;
 std::array<int,6> presetPositions{};presetPositions.fill(presetStart);
 std::map<std::string,preview::U> imageCache;
 auto applyPreset=[&](int selected,int delta){
  auto list=readPresets(presetFile,selected==5?"trees":selected==0?"oscilloscope":selected==1?"simple_tunnel":"cube_spectrum");
  presetName=names[selected];
  if(list.empty())return;
  auto& pos=presetPositions[selected];int n=int(list.size());pos=((pos%n+delta%n)%n+n)%n;
  const auto& p=list[pos];presetName=p.id;auto& g=scenes[selected]->gl;
  auto dir=std::filesystem::path(argv[1]).parent_path().parent_path().parent_path()/"tex";
  auto image=[&](std::string name)->preview::U{
   if(name=="-"||name.empty())return 0;
   if(auto i=name.find('*');i!=std::string::npos)name.replace(i,1,"front");
   auto path=(dir/name).string();if(imageCache.contains(path))return imageCache.at(path);
   try{return imageCache[path]=preview::TunnelMaterial::image(path);}catch(const std::exception& e){std::cerr<<"[preset] "<<e.what()<<'\n';return 0;}
  };
  if(selected==1){if(texture.empty())if(auto id=image(p.texture))g.tunnel.base=id;}
  else {g.presetWall=backdrop.empty()?image(p.bg):0;g.programs.presetEnv=image(p.fg);}
  std::cout<<"[preset] "<<pos+1<<"/"<<n<<" "<<p.id<<" bg="<<p.bg<<" fg="<<p.fg<<std::endl;
 };
 activate(index);applyPreset(index,0);
 auto fallback=[&](const std::exception& e){
  std::cerr<<"[audio] "<<e.what()<<". Switching to DEMO input.\n";
  demo=true;
 };
 if(!demo){
  std::cerr<<"[audio] opening playback monitor\n";
  try{audio.open(source);}catch(const std::runtime_error& e){fallback(e);}
 }
 using Clock=std::chrono::steady_clock;
 auto start=Clock::now(),last=start,report=start;
 int frames=0,batch=0;
 double phase=0;
 std::string label=demo?"DEMO":"LIVE";
 float level=0;
 while((!limit||frames<limit)&&window.events()){
  auto frameStart=Clock::now();
  if(window.change||(switchEvery&&frames&&frames%switchEvery==0)){
   int next=(index+(window.change?window.change:1)+6)%6;
   try{activate(next);index=next;applyPreset(index,0);}
   catch(const std::exception& e){
    std::cerr<<"Scene change failed: "<<e.what()<<std::endl;
    scenes[next].reset();scenes[index]->gl.select(0);
   }
  }
  if(window.presetChange)applyPreset(index,window.presetChange);
  tunnel=index==1;
  auto& vm=*scenes[index];
  auto step=vm.exports.at("V step()"),render=vm.exports.at("V render()");
  int w=0,h=0;SDL_GL_GetDrawableSize(window.win,&w,&h);
  if(w<2||h<2){SDL_Delay(16);continue;}
  vm.gl.resize(w,h);vm.state[209]=w;vm.state[210]=h;
  auto now=Clock::now();
  double elapsed=std::chrono::duration<double>(now-last).count();last=now;
  vm.dt=frames?float(std::clamp(elapsed,.0001,.1)):1.f/165;
  if(demo){
   phase+=vm.dt;
   for(size_t i=0;i<vm.samples.size();++i)
    vm.samples[i]=.52f*std::sin(.055*i+phase*4)+.21f*std::sin(.09*i-phase*7);
   if(vm.cubeMode){
    for(size_t i=0;i<vm.samples.size();++i){
     double a=6.283185307*i/48000;
     vm.samples[i]=.35f*std::sin(a*(140+90*std::sin(phase*3)))+
      .24f*std::sin(a*(1100+800*std::sin(phase*2)))+
      .16f*std::sin(a*(6800+4600*std::cos(phase*2.7)));
    }
   }
   audio.peak=.73f;
  }else{
   try{audio.poll(vm.samples,gain,elapsed);}
   catch(const std::runtime_error& e){fallback(e);label="DEMO";vm.samples.fill(0);}
  }
  level=std::max(audio.peak,level*std::exp(-5*vm.dt));audio.peak=0;
  if(vm.cubeMode){
   fft.update(vm.samples,vm.spectrum,vm.dt);
   vm.wallPhase+=vm.dt*(.6f+level);
  }
  if(index==5){vm.motion=1.2f+level*2.8f;preview::glClearColor(.002f,.003f,.012f,1);preview::glClear(0x4100);}
  if(tunnel){
   vm.motion=1.2f+level*2.8f;
   vm.gl.tunnel.level=level;
   preview::glClearColor(.002f,.003f,.012f,1);
   preview::glClear(0x4100);
  }
  vm.draws=vm.passes=0;
  for(auto entry:{step,render}){
   vm.run(entry);
   if(!vm.stack.empty()||!vm.frames.empty())throw std::runtime_error("Unbalanced VM stack");
  }
  if(tunnel && vm.draws!=6)throw std::runtime_error("Expected six tunnel draws");
  if(!vm.targets.empty()||vm.gl.active||vm.gl.targets.size()>4)throw std::runtime_error("Render target leak");
  if(index==5&&frames==0)std::cout<<"Trees draws="<<vm.draws<<std::endl;
  if(window.hud)overlay(w,h,label,level);
  if(window.showName)preview::presetLabel(w,h,presetName);
  if(snapshot&&frames+1==(limit?limit:3)){
   std::filesystem::create_directories("captures");
   vm.gl.save(index==5?"captures/trees.ppm":vm.cubeMode?"captures/cube_spectrum.ppm":tunnel?"captures/simple_tunnel.ppm":"captures/oscilloscope.ppm");
  }
  SDL_GL_SwapWindow(window.win);
  if(!frames){
   std::cerr<<"[video] first scene frame "<<w<<"x"<<h<<std::endl;
   if(fullscreen){std::cerr<<"[video] entering desktop fullscreen\n";window.toggle();}
  }
  if(window.cap165)std::this_thread::sleep_until(frameStart+std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(1.0/165.0)));
  ++frames;++batch;
  auto end=Clock::now();
  auto interval=std::chrono::duration<double>(end-report).count();
  if(interval>=.5||frames==limit){
   std::ostringstream s;
   s<<(demo?"DEMO ":"LIVE ")<<std::fixed<<std::setprecision(1)<<batch/interval<<" FPS  "<<std::setprecision(2)<<1000*interval/batch<<" MS";
   label=s.str();
   std::string title=std::string("OpenMorphyre | ")+names[index]+" | "+std::to_string(w)+"x"+std::to_string(h)+" | "+label+(window.cap165?" | CAP 165":" | UNCAPPED");
   SDL_SetWindowTitle(window.win,title.c_str());
   std::cout<<title<<" peak="<<level<<std::endl;
   report=end;batch=0;
  }
 }
 for(int i=2;i<6;++i)if(scenes[i]){
  auto& v=*scenes[i];v.run(v.exports.at("V kill()"));
  if(!v.buffers.empty()||!v.heap.empty()||!v.stack.empty())throw std::runtime_error("Cube cleanup incomplete");
  std::cout<<"PASS "<<names[i]<<" cleanup\n";
 }
 if(scenes[1]){
  auto& v=*scenes[1];v.run(v.exports.at("V kill()"));
  if(!v.buffers.empty()||!v.heap.empty()||!v.shaders.empty()||!v.textures.empty()||!v.stack.empty())
   throw std::runtime_error("Tunnel cleanup incomplete");
  std::cout<<"PASS Simple Tunnel cleanup\n";
 }
 std::cout<<"First Light finished "<<frames<<" frames\n";
 return 0;
}catch(const std::exception& e){std::cerr<<"First Light: "<<e.what()<<'\n';return 1;}
