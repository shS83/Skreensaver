#pragma once
// SDL2 Linux ABI subset. Prefer the system declarations when installed.
#if __has_include(<SDL2/SDL.h>)
#include <SDL2/SDL.h>
#else
constexpr int SDL_GL_DEPTH_SIZE=6;
struct SDL_Window;
using SDL_GLContext=void*;
union SDL_Event{uint32_t type;uint64_t pad[7];};
extern "C" {
int SDL_Init(uint32_t);
void SDL_Quit();
const char* SDL_GetError();
const char* SDL_GetCurrentVideoDriver();
SDL_Window* SDL_CreateWindow(const char*,int,int,int,int,uint32_t);
void SDL_DestroyWindow(SDL_Window*);
void SDL_SetWindowTitle(SDL_Window*,const char*);
int SDL_SetWindowFullscreen(SDL_Window*,uint32_t);
SDL_GLContext SDL_GL_CreateContext(SDL_Window*);
void SDL_GL_DeleteContext(SDL_GLContext);
void SDL_GL_GetDrawableSize(SDL_Window*,int*,int*);
int SDL_GL_SetSwapInterval(int);
int SDL_GL_SetAttribute(int,int);
void SDL_GL_SwapWindow(SDL_Window*);
int SDL_PollEvent(SDL_Event*);
const uint8_t* SDL_GetKeyboardState(int*);
void SDL_Delay(uint32_t);
}
#endif
extern "C" void glLoadIdentity();
#if !__has_include(<SDL2/SDL.h>)
extern "C" void SDL_SetMainReady();
extern "C" void* SDL_GL_GetProcAddress(const char*);
extern "C" void SDL_EnableScreenSaver();
extern "C" int SDL_ShowCursor(int);
#endif
#include <chrono>
#include "PresetLabel.hpp"
struct Window{
 using Clock=std::chrono::steady_clock;
 bool hold=false,playerControls=false;
 Clock::time_point helpAt{},holdAt{};
 void keyDown(int scan){
  if(scan==17)toggleName(); // N
  if(!playerControls)return;
  if(scan==58)helpAt=Clock::now(); // F1
  if(scan==11){hold=!hold;holdAt=Clock::now();} // H
 }
 bool showName=false;
 const char* fullState=std::getenv("OPENMORPHYRE_FULLSCREEN_STATE");
 const char* nameState=std::getenv("OPENMORPHYRE_NAME_STATE");
 void toggleName(){
  showName=!showName;
  if(nameState)std::ofstream(nameState)<<int(showName);
  std::cout<<"[video] preset name "<<(showName?"ON":"OFF")<<std::endl;
 }
 SDL_Window* win=nullptr;
 SDL_GLContext context=nullptr;
 int change=0,presetChange=0;bool prevArrow=false,prevPreset=false;
 bool full=false,hud=true,prevF=false,prevH=false,prevV=false,cap165=true;
 void init(bool fullscreen,bool vsync){
  if(nameState)std::ifstream(nameState)>>showName;
  if(fullState){int saved; if(std::ifstream(fullState)>>saved)fullscreen=(saved!=0); }
  std::cerr<<"[video] SDL init\n";
#ifdef _WIN32
  SDL_SetMainReady();
#endif
  if(SDL_Init(0x20))throw std::runtime_error(SDL_GetError());
  std::cerr<<"[video] driver "<<SDL_GetCurrentVideoDriver()<<", creating 1280x720 window\n";
  SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE,24);
  win=SDL_CreateWindow("Phosphene 0.1.30",0x2fff0000,0x2fff0000,1280,720,0x2022 | (fullscreen?0x1001:0));
  if(!win)throw std::runtime_error(SDL_GetError());
  SDL_EnableScreenSaver();
  SDL_ShowCursor(0);
  std::cerr<<"[video] creating GL context\n";
  context=SDL_GL_CreateContext(win);
  if(!context)throw std::runtime_error(SDL_GetError());
#ifdef _WIN32
  if(!SDL_GL_GetProcAddress("glCreateShader") || !SDL_GL_GetProcAddress("glBindFramebuffer"))
   throw std::runtime_error("Phosphene requires a hardware OpenGL compatibility context");
#endif
  if(SDL_GL_SetSwapInterval(vsync?1:0))std::cerr<<"Swap interval: "<<SDL_GetError()<<'\n';
  preview::glClearColor(.02f,.01f,.06f,1.f);
  preview::glClear(0x4000);
  SDL_GL_SwapWindow(win);
  std::cerr<<"[video] window presented\n";
  full=fullscreen;
  if(fullState)std::ofstream(fullState)<<int(full);
  std::cout<<"GL renderer "<<preview::glGetString(0x1f01)<<'\n';
 }
 void toggle(){
  if(SDL_SetWindowFullscreen(win,full?0:0x1001))std::cerr<<SDL_GetError()<<'\n';
  else {full=!full; if(fullState)std::ofstream(fullState)<<int(full);}
 }
 bool events(){
  SDL_Event ev;
  while(SDL_PollEvent(&ev)){
   if(ev.type==0x100){std::cerr<<"[video] SDL_QUIT\n";return false;}
#if __has_include(<SDL2/SDL.h>)
   if(ev.type==SDL_KEYDOWN&&!ev.key.repeat)keyDown(ev.key.keysym.scancode);
#else
   // SDL2 KeyboardEvent: repeat at 13, keysym.scancode at 16.
   if(ev.type==0x300){
    auto bytes=reinterpret_cast<const unsigned char*>(&ev);
    int32_t scan;std::memcpy(&scan,bytes+16,sizeof scan);
    if(!bytes[13])keyDown(scan);
   }
#endif
  }
  auto keys=SDL_GetKeyboardState(nullptr);
  bool arrow=keys[79]||keys[80];
  change=arrow&&!prevArrow?(keys[79]?1:-1):0;prevArrow=arrow;
  bool pa=keys[81]||keys[82];presetChange=pa&&!prevPreset?(keys[82]?1:-1):0;prevPreset=pa;
  if(keys[68]&&!prevF)toggle(); // F11
  if(!playerControls&&keys[11]&&!prevH)hud=!hud; // H
  if(keys[25]&&!prevV){cap165=!cap165;std::cout<<"[video] FPS limit "<<(cap165?"165":"OFF")<<std::endl;}
  prevV=keys[25];prevF=keys[68];prevH=keys[11];
  if(keys[41])std::cerr<<"[video] Escape\n";
  return !keys[41]; // Escape
 }
 ~Window(){
  if(context)SDL_GL_DeleteContext(context);
  if(win)SDL_DestroyWindow(win);
  SDL_Quit();
 }
};
extern "C" void glLoadIdentity();
inline void overlay(int w,int h,const std::string& label,float peak){
 using namespace preview;
 glDisable(0xde1);glDisable(0xbe2);
 glMatrixMode(0x1701);glLoadIdentity();glMatrixMode(0x1700);glLoadIdentity();
 static const std::map<char,unsigned> glyphs={
  {'0',075557},{'1',026227},{'2',071747},{'3',071717},{'4',055711},
  {'5',074717},{'6',074757},{'7',071111},{'8',075757},{'9',075717},
  {'F',074644},{'P',075744},{'S',074717},{'M',057555},{'.',000002},
  {'D',065556},{'E',074647},{'O',075557},{'L',044447},{'I',072227},
  {'V',055552},{' ',0}};
 float s=float(std::max(2,h/360));
 auto rect=[&](float x,float y,float a,float b){
  float l=x*2/w-1,r=(x+a)*2/w-1,t=1-y*2/h,d=1-(y+b)*2/h;
  float pts[4][3]={{l,t,0},{l,d,0},{r,d,0},{r,t,0}};
  for(auto& p:pts)glVertex3fv(p);
 };
 glBegin(7);
 float width=(label.size()*4+5)*s;
 glColor4f(.035f,.04f,.10f,1);rect(5*s,5*s,width,12*s);
 glColor4f(.73f,.9f,1,1);
 float x=8*s;
 for(char c:label){
  unsigned bits=glyphs.at(c);
  for(int i=0;i<15;++i)if(bits&(1u<<(14-i)))rect(x+(i%3)*s,(8+i/3)*s,s,s);
  x+=s*4;
 }
 glColor4f(.12f,.86f,.86f,1);rect(8*s,15*s,(width-6*s)*peak,s);glEnd();
}
