#ifdef _WIN32
#include "WindowsHost.hpp"
#else
#pragma once
#include <unistd.h>
#include <fcntl.h>
#include <sys/wait.h>
#include <spawn.h>
#include <cerrno>
#include <cstring>
#include <cstdio>
struct Monitor{
 pid_t child=-1;
 int fd=-1;
 std::array<float,4096> history{};
 std::array<std::array<float,4096>,2> stereo{};
 size_t pos=0;
 std::array<unsigned char,8192> bytes{};
 size_t tail=0;
 double idle=0;
 float peak=0;
 bool received=false;
 void open(std::string source){
  if(source.empty()){
   FILE* cmd=popen("pactl get-default-sink","r");
   if(!cmd)throw std::runtime_error("pactl unavailable");
   char line[1024]={};
   if(fgets(line,sizeof(line),cmd))source=std::string(line,strcspn(line,"\r\n"));
   if(pclose(cmd)!=0||source.empty())throw std::runtime_error("Default sink unavailable. Check pipewire-pulse or use --demo");
   source+=".monitor";
  }
  if(!source.ends_with(".monitor"))throw std::runtime_error("Expected a playback .monitor source");
  int pipefd[2];
  if(pipe2(pipefd,O_CLOEXEC))throw std::runtime_error("audio pipe");
  fd=pipefd[0];
  if(fcntl(fd,F_SETFL,O_NONBLOCK)<0){close(pipefd[1]);throw std::runtime_error("nonblocking audio");}
  std::string args[]={"parec","--device="+source,"--raw","--format=float32le","--rate=48000","--channels=2","--latency-msec=12","--client-name=Phosphene"};
  char* av[9]={};
  for(int i=0;i<8;++i)av[i]=args[i].data();
  posix_spawn_file_actions_t act;
  posix_spawn_file_actions_init(&act);
  posix_spawn_file_actions_adddup2(&act,pipefd[1],STDOUT_FILENO);
  pid_t pid;
  int err=posix_spawnp(&pid,av[0],&act,nullptr,av,environ);
  posix_spawn_file_actions_destroy(&act);close(pipefd[1]);
  if(err)throw std::runtime_error(std::string("parec: ")+strerror(err));
  child=pid;
  std::cout<<"Audio monitor "<<source<<" (48 kHz stereo)\n";
 }
 ~Monitor(){
  if(fd>=0)close(fd);
  if(child>0){
   kill(child,SIGTERM);
   while(waitpid(child,nullptr,0)<0&&errno==EINTR){}
  }
 }
 void poll(std::array<float,4096>& dst,float gain,double dt){
  idle+=dt;
  for(int block=0;block<16;++block){
   ssize_t got=read(fd,bytes.data()+tail,bytes.size()-tail);
   if(got<0&&(errno==EAGAIN||errno==EWOULDBLOCK))break;
   if(got<0&&errno==EINTR)continue;
   if(got<=0)throw std::runtime_error("Monitor disconnected. Check pactl list short sources or use --demo");
   size_t n=tail+got;
   for(size_t j=0;j+8<=n;j+=8){
    for(int ch=0;ch<2;ch++){
    float x;std::memcpy(&x,bytes.data()+j+4*ch,4);
    x=std::isfinite(x)?std::clamp(x*gain,-1.f,1.f):0.f;
    peak=std::max(peak,std::abs(x));
    stereo[ch][pos]=x;
    }
    history[pos]=.5f*(stereo[0][pos]+stereo[1][pos]);pos=(pos+1)%history.size();
    received=true;idle=0;
   }
   tail=n%8;std::memmove(bytes.data(),bytes.data()+n-tail,tail);
  }
  if(idle>.25){history.fill(0);stereo={};}
  std::rotate_copy(history.begin(),history.begin()+pos,history.end(),dst.begin());
 }
};

#endif
