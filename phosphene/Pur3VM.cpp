#include <algorithm>
#include <memory>
#include <utility>
#include <random>
#include <filesystem>
#include <iomanip>
#include <array>
#include <map>
#include <deque>
#include <sstream>
#include <bit>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <vector>
#include <stdexcept>
#include <cmath>
#include <string>
#include <functional>
using Word=uint32_t;
#ifdef PUR3_GL
#include "PreviewGL.hpp"
#endif
struct VM {
#ifdef PUR3_GL
 preview::Renderer gl;
#endif
 bool live=false,hasBump=false;float motion=1.f;
 float dt=1.f/165;
 float travelRate=0;
 using CameraPoint=std::array<float,3>;
 std::function<void(CameraPoint&,CameraPoint&,CameraPoint&)> onLookAt;
 unsigned draws=0,passes=0;
 struct Frame {size_t base,ret; std::vector<Word> locals; bool cleaned=false;};
 std::vector<Word> code,stack;
 std::vector<Frame> frames;
 std::array<float,16> matrix{},modelView{};
 bool captured=false, trace=false, startup=false;
 size_t registration=0;
 std::mt19937 rng{0x50555233u};
 std::map<Word,std::string> textures;
 std::array<float,4096> samples{};
 Word nextHandle=1;
 struct Buffer {Word type,count,address=0; bool locked=false;};
 std::map<Word,Buffer> buffers;
 void capture(Word h,const Buffer& b){
  if(live)return;
  if(b.type==2){
   if(b.count%4)throw std::runtime_error("expected N3V3 quads");
   std::filesystem::create_directories("captures");
   std::ofstream obj("captures/oscilloscope.obj"),csv("captures/oscilloscope.csv");
   obj<<"# Isolated PUR3 oscilloscope geometry, synthetic input\n"<<std::setprecision(9);
   csv<<"vertex,nx,ny,nz,x,y,z\n"<<std::setprecision(9);
   for(Word i=0;i<b.count;++i){
    float v[6];
    csv<<i;
    for(Word j=0;j<6;++j){
     v[j]=std::bit_cast<float>(deref(b.address+6*i+j));
     if(!std::isfinite(v[j]))throw std::runtime_error("nonfinite N3V3");
     csv<<','<<v[j];
    }
    csv<<'\n';
    obj<<"v "<<v[3]<<' '<<v[4]<<' '<<v[5]<<"\nvn "<<v[0]<<' '<<v[1]<<' '<<v[2]<<'\n';
   }
   for(Word i=1;i<=b.count;i+=4){
    obj<<"f";
    for(Word j=i;j<i+4;++j)obj<<' '<<j<<"//"<<j;
    obj<<'\n';
   }
   obj.close();csv.close();
   if(!obj||!csv)throw std::runtime_error("N3V3 export failed");
   if(!live)std::cout<<"CAPTURE captures/oscilloscope.obj / .csv\n";
   return;
  }
  if(b.type!=3)throw std::runtime_error("unknown vertex layout");
  std::filesystem::create_directories("captures");
  std::ostringstream name;name<<"captures/vb_"<<std::setw(4)<<std::setfill('0')<<h;
  std::ofstream csv(name.str()+".csv"),obj(name.str()+".obj");
  if(!csv||!obj)throw std::runtime_error("capture open failed");
  csv<<"vertex,component,raw_u32,float\n";obj<<"# Experimental T2_N3_V3 capture; topology inferred for four-vertex quad\n";
  csv<<std::setprecision(9);obj<<std::setprecision(9);
  for(Word i=0;i<b.count;++i){float v[8];for(Word j=0;j<8;++j){auto w=deref(b.address+i*8+j);v[j]=std::bit_cast<float>(w);if(!std::isfinite(v[j]))throw std::runtime_error("nonfinite vertex");csv<<i<<','<<j<<','<<w<<','<<v[j]<<'\n';}obj<<"v "<<v[5]<<' '<<v[6]<<' '<<v[7]<<"\nvt "<<v[0]<<' '<<v[1]<<"\nvn "<<v[2]<<' '<<v[3]<<' '<<v[4]<<'\n';}
  if(b.count==4)obj<<"f 1/1/1 2/2/2 3/3/3 4/4/4\n";
  if(!csv||!obj)throw std::runtime_error("capture write failed");
  if(!live)std::cout<<"CAPTURE "<<name.str()<<".obj / .csv\n";
 }

 std::map<Word,std::vector<Word>> heap;

 static constexpr Word heapTag=0x20000000u;
 // Reuse holes left by resized vertex buffers. Keep a guard word per allocation.
 Word allocate(Word n){
  if(!n||n>1048576)throw std::runtime_error("heap allocation range");
  Word a=heapTag+1;
  for(const auto& [start,block]:heap){
   if(a+n<start)break;
   a=start+Word(block.size())+1;
  }
  if(a+n>heapTag+16777216)throw std::runtime_error("heap allocation range");
  heap.emplace(a,std::vector<Word>(n));
  return a;
 }
 void release(Word a){if(!heap.erase(a))throw std::runtime_error("invalid free");}
 Word& heapWord(Word a){auto it=heap.upper_bound(a);if(it==heap.begin())throw std::runtime_error("heap address range");--it;return it->second.at(a-it->first);}

 std::map<Word,std::pair<std::string,std::string>> shaders;
 std::string stringAt(Word addr){std::string out;for(unsigned i=0;i<4096;++i){auto c=deref(addr+i);if(!c)return out;if(c>127)throw std::runtime_error("invalid string word");out+=char(c);}throw std::runtime_error("unterminated string");}
 void initialize(){if(code.size()<2||code[code.size()-2]!=43||!registration)throw std::runtime_error("startup layout not recognized");auto start=target(code.back());if(start>=registration||code.at(start)!=5||code.at(start+2)!=3)throw std::runtime_error("startup metadata not recognized");std::fill(globals.begin(),globals.end(),0);startup=true;try{run(start+4);startup=false;}catch(...){startup=false;throw;}}
 std::map<int32_t,std::string> imports;
 std::map<std::string,size_t> exports;
 std::vector<Word> globals=std::vector<Word>(1<<20);
 std::deque<std::string> history;
 static constexpr Word globalTag=0x80000000u;
 static constexpr Word localTag=0x40000000u;
 Word& deref(Word a){if(a&globalTag)return globals.at(a&~globalTag);if(a&localTag){auto depth=(a>>20)&255;auto offset=int32_t(a&0xfffff)-524288;auto& f=frames.at(depth);if(offset>=0)return f.locals.at(offset);auto i=int64_t(f.base)+offset;if(i<0||size_t(i)>=stack.size())throw std::runtime_error("argument pointer range");return stack.at(i);}if(a&heapTag)return heapWord(a);throw std::runtime_error("untagged pointer");}
 void symbols(){
  imports.clear();exports.clear();registration=0;
  auto sig=[&](int j){std::string s;while(j>=0){auto op=code[j],a=code[j+1];if(op==30&&a<=127)s+=char(a);else if(op==31){for(int k=0;k<4;++k)s+=char(a>>(8*k));}else break;j-=2;}while(!s.empty()&&s.back()==0)s.pop_back();return std::pair{s,j};};
  for(size_t i=2;i<code.size();i+=2){if(code[i]==2){auto [s,j]=sig(int(i)-2);if(j>=0&&code[j]==10&&s.find('(')!=std::string::npos&&s.ends_with(')')){imports[code[j+1]]=s;if(!registration)registration=j;}}else if(code[i]==1&&i>=4&&code[i-2]==30){auto [s,j]=sig(int(i)-4);auto a=code[i-1];if(a<code.size()&&a%2==0&&s.find('(')!=std::string::npos&&s.ends_with(')'))exports[s]=a;}}
 }

 Word pop(){if(stack.empty())throw std::runtime_error("stack underflow");auto v=stack.back();stack.pop_back();return v;}
 Word& slot(int32_t a){auto& f=frames.back();if(a>=0)return f.locals.at(a);auto i=int64_t(f.base)+a;if(i<0||size_t(i)>=stack.size())throw std::runtime_error("argument index");return stack.at(i);}
 size_t target(int32_t a){if(a<0||a%2||size_t(a)>=code.size())throw std::runtime_error("invalid target");return a;}
 bool anyScene=false;float level=0;
 std::function<void(Word,Word,Word,Word)> onDraw;
 std::map<std::string,std::string> preset;
 std::function<void(const std::string&,Word)> onTexLoad;
 std::function<void(Word,Word,Word,const std::vector<float>&)> onFloatTexture;
 std::function<void(Word)> onTexDestroy;
 std::function<void(const std::string&,std::vector<float>)> onUniform;
#include "CubeHost.hpp"
#include "HostCalls.hpp"
 bool renderCall(const std::string& n){
  if(n=="V texRenderBegin(I,I)"||n=="V texRenderBegin(I,I,I)"){
   if(n.ends_with("I,I,I)"))pop();
   int h=int32_t(pop()),w=int32_t(pop());
   if(!live)std::cout<<"BEGIN "<<w<<" "<<h<<"\n";
   ++passes;targets.push_back(nextHandle++);
#ifdef PUR3_GL
   gl.begin(targets.back(),w,h);
#endif

  }else if(n=="I texRenderEnd()"){
   if(targets.empty())throw std::runtime_error("unbalanced render target");
   Word h=targets.back();targets.pop_back();textures[h]="target";
#ifdef PUR3_GL
   gl.select(targets.empty()?0:targets.back());
#endif

   stack.push_back(h);if(!live)std::cout<<"END "<<h<<"\n";
  }else if(n=="V texRenderFinished(I)"){
   auto h=pop();if(!textures.erase(h))throw std::runtime_error("unknown target");
#ifdef PUR3_GL
   gl.release(h);
#endif

   for(auto& unit:bound)if(unit==h)unit=0;
   if(!live)std::cout<<"FREE "<<h<<"\n";
  }else if(n=="V glClear(F,F,F,F,I)"){
   auto mask=pop();float c[4];
   for(int i=3;i>=0;--i)c[i]=std::bit_cast<float>(pop());
#ifdef PUR3_GL
   gl.clear(mask,c);
#endif

   if(!live)std::cout<<"CLEAR "<<mask<<" "<<c[0]<<" "<<c[1]<<" "<<c[2]<<" "<<c[3]<<"\n";
  }else if(n=="V glSetInt(I,I)"){
   auto val=pop(),key=pop();state[key]=val;
  }else if(n=="I glGetInt(I)"){
   stack.push_back(state.at(pop()));
  }else if(n=="V shaderBind(I)"){
   shader=pop();if(shader&&!shaders.contains(shader))throw std::runtime_error("shader handle");
  }else if(n=="V texBind(I,I)"){
   Word tex=pop(),unit=pop();
   if(tex&&!textures.contains(tex))throw std::runtime_error("texture handle");
   bound.at(unit)=tex;
  }else if(n=="V getMatrix(I,*F[16])"){
   auto dst=pop(),kind=pop();
   if(kind>1)throw std::runtime_error("matrix slot");
   for(int i=0;i<16;++i)deref(dst+i)=std::bit_cast<Word>((kind?matrix:modelView)[i]);
  }else if(n=="V vbRender(I,I,I,I)"){
   Word count=pop(),first=pop(),mode=pop(),id=pop();
   if(onDraw){onDraw(id,mode,first,count);++draws;return true;}
   auto& b=buffers.at(id);
#ifdef PUR3_GL
   if(!count||!(mode==4?count%4==0:cubeMode&&mode==3&&count%3==0)||!shader||b.locked||!b.address||first>b.count||count>b.count-first)throw std::runtime_error("draw range");
#else
   // VM probe only: memory safety checks, no renderer restrictions.
   if(b.locked||!b.address||first>b.count||count>b.count-first)throw std::runtime_error("draw range");
#endif
#ifdef PUR3_GL
   gl.draw(*this,id,first,count);
#endif

   ++draws;
   if(!live)std::cout<<"DRAW "<<id<<" mode="<<mode<<" count="<<count<<" shader="<<shader<<" tex="<<bound[0]<<" target="<<(targets.empty()?0:targets.back())<<" color="<<state[205]<<" blend="<<state[203]<<","<<state[204]<<"\n";
  }else return false;
  return true;
 }
 Word shader=0;
 std::vector<Word> targets;
 std::map<Word,Word> state{{209,1280},{210,720}};
 std::array<Word,8> bound{};
 void run(size_t pc,std::vector<Word> args={}){
  stack=std::move(args);frames={{stack.size(),0,{}}};captured=false;history.clear();
  for(int steps=0;steps<(anyScene?120000000:12000000);++steps){if(startup&&pc==registration){if(!stack.empty())throw std::runtime_error("startup stack not empty");return;}size_t at=pc;auto op=code.at(pc++);auto a=std::bit_cast<int32_t>(code.at(pc++));
   if(trace){std::ostringstream o;o<<"PC "<<at<<" OP "<<op<<" ARG "<<a<<" stack="<<stack.size()<<" depth="<<frames.size();history.push_back(o.str());if(history.size()>32)history.pop_front();}
   try{switch(op){
   case 65:{
    float v[3];for(int i=2;i>=0;--i)v[i]=std::bit_cast<float>(pop());
    stack.push_back(std::bit_cast<Word>(std::hypot(v[0],v[1],v[2])));
    break;
   }
   case 64:{
    float b[3],v=0;
    for(int i=2;i>=0;--i)b[i]=std::bit_cast<float>(pop());
    for(int i=2;i>=0;--i)v+=std::bit_cast<float>(pop())*b[i];
    stack.push_back(std::bit_cast<Word>(v));
    break;
   }
   case 80:{ // provisional scalar linear interpolation, inferred from call sites
    float t=std::bit_cast<float>(pop()),b=std::bit_cast<float>(pop()),a=std::bit_cast<float>(pop());
    stack.push_back(std::bit_cast<Word>(a+(b-a)*t));break;
   }
   case 84:case 85:{
    // VECTOR3_INTERP2 / INTERP4. Uniform Catmull-Rom is provisional.
    const float t=std::bit_cast<float>(pop());
    std::array<std::array<float,3>,4> p{};
    for(int i=op==85?3:2;i>=(op==85?0:1);--i)
     for(int j=2;j>=0;--j)p[i][j]=std::bit_cast<float>(pop());
    for(int j=0;j<3;++j){
     float a=p[0][j],b=p[1][j],c=p[2][j],d=p[3][j];
     float v=op==84?b+(c-b)*t:
      b+0.5f*t*((c-a)+t*((2*a-5*b+4*c-d)+t*(3*(b-c)+d-a)));
     stack.push_back(std::bit_cast<Word>(v));
    }
    break;
   }
   case 75:{
    // MATLOOKAT: destination, input matrix, eye, target, up.
    using V=std::array<float,3>;
    auto read=[&](){
     Word addr=pop();
     V v{};
     for(int i=0;i<3;++i)v[i]=std::bit_cast<float>(deref(addr+i));
     return v;
    };
    auto cross=[](V a,V b)->V{return {a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]};};
    auto norm=[](V v){
     float n=std::hypot(v[0],v[1],v[2]);
     if(!(n>0)||!std::isfinite(n))throw std::runtime_error("invalid camera basis");
     for(auto& x:v)x/=n;
     return v;
    };
    auto up=read(),targetPos=read(),eye=read();
    if(onLookAt)onLookAt(eye,targetPos,up);
    Word src=pop(),dst=pop();
    V z=eye;
    for(int i=0;i<3;++i)z[i]-=targetPos[i];
    z=norm(z);
    V x=norm(cross(up,z)),y=cross(z,x);
    float m[16]{},view[16]{};
    for(int i=0;i<16;++i){
     m[i]=std::bit_cast<float>(deref(src+i));
     deref(dst+i);
    }
    int row=0;
    for(auto axis:{x,y,z}){
     for(int j=0;j<3;++j){
      view[row+4*j]=axis[j];
      view[row+12]-=axis[j]*eye[j];
     }
     ++row;
    }
    view[15]=1;
    for(int i=0;i<16;++i){
     float v=0;
     for(int k=0;k<4;++k)v+=m[i%4+4*k]*view[4*(i/4)+k];
     deref(dst+i)=std::bit_cast<Word>(v);
    }
    break;
   }
   case 74:{auto dst=pop();for(int i=0;i<16;++i)deref(dst+i);for(int i=0;i<16;++i)deref(dst+i)=std::bit_cast<Word>(i%5==0?1.0f:0.0f);break;}
   case 115:{auto index=int32_t(pop());auto base=pop();if(!(base&(globalTag|localTag|heapTag))){stack.push_back(base+Word(index)*Word(a));break;}if(index<0||a<=0||uint64_t(index)*uint32_t(a)>0xfffff)throw std::runtime_error("indexed address range");auto dst=base+Word(index)*Word(a);deref(base);deref(dst);stack.push_back(dst);break;}
   // ADD immediate. PC 23428 uses an integer loop index, other sites
   // use addresses. As for OP100, validate pointers on dereference.
   case 114:{auto value=pop();stack.push_back(value+Word(a));break;}
   case 101:{auto b=pop(),x=pop();stack.push_back(x-b);break;}
   case 102:{auto b=pop(),x=pop();stack.push_back(x*b);break;}
   case 106:{auto b=int32_t(pop()),x=int32_t(pop());stack.push_back(x<=b);break;}
   case 10:if(a<0||size_t(a)>=globals.size())throw std::runtime_error("global address range");stack.push_back(globalTag|Word(a));break;
   case 60:case 61:case 62:case 63:case 66:{
    using Vec=std::array<float,3>;
    auto readVec=[&](){
     Vec v{};
     for(int i=2;i>=0;--i)v[i]=std::bit_cast<float>(pop());
     return v;
    };
    Vec v{};
    if(op==62 || op==66){
     float k=op==62?std::bit_cast<float>(pop()):1.f;
     v=readVec();
     if(op==66){
      float length=std::hypot(v[0],v[1],v[2]);
      k=length==0?0:1/length;
     }
     for(auto& x:v)x*=k;
    }else{
     auto b=readVec(),x=readVec();
     for(int i=0;i<3;++i){
      int j=(i+1)%3,k=(i+2)%3;
      v[i]=op==60?x[i]+b[i]:op==61?x[i]-b[i]:x[j]*b[k]-x[k]*b[j];
     }
    }
    for(float x:v)stack.push_back(std::bit_cast<Word>(x));
    break;
   }
   case 26:stack.push_back(std::bit_cast<Word>(float(std::bit_cast<int32_t>(pop()))));break;
   case 105:{auto b=int32_t(pop()),x=int32_t(pop());stack.push_back(x>=b);break;}
   case 112:{auto b=pop(),x=pop();stack.push_back(x|b);break;}
   case 20:case 22:{
    auto b=pop(),x=pop();if(b>=32)throw std::runtime_error("shift range");
    stack.push_back(op==20?x>>b:x<<b);break;
   }
   case 25:{
    float x=std::bit_cast<float>(pop());
    if(!(x>=-2147483648.f && x<2147483648.f))throw std::runtime_error("float conversion range");
    stack.push_back(Word(int32_t(x)));break;
   }
   case 111:{auto b=pop(),x=pop();stack.push_back(x & b);break;}
   case 126:case 127:case 128:{
    auto b=std::bit_cast<float>(pop()),x=std::bit_cast<float>(pop());
    stack.push_back(op==126?x<=b:op==127?x>b:x<b);
    break;
   }
   case 32:if(a<0||a>524288)throw std::runtime_error("frame size "+std::to_string(a));frames.back().locals.resize(a);break;
   case 11:slot(a);stack.push_back(localTag|Word((frames.size()-1)<<20)|Word(a+524288));break;
   case 12:{auto v=slot(a);stack.push_back(v);break;}
   case 104:case 103:{auto b=int32_t(pop()),x=int32_t(pop());if(!b||(x==INT32_MIN&&b==-1))throw std::runtime_error("integer division range");stack.push_back(Word(op==104?x%b:x/b));break;}
   case 100:{auto b=pop(),x=pop();stack.push_back(x+b);break;}
   case 107:{auto b=int32_t(pop()),x=int32_t(pop());stack.push_back(x>b);break;}
   case 108:{auto b=int32_t(pop()),x=int32_t(pop());stack.push_back(x<b);break;}
   case 117:{auto z=pop(),y=pop(),x=pop();stack.push_back(x+y*z);break;}
   case 116:{auto addr=pop();deref(addr)+=Word(a);break;}
   case 110:{auto b=pop(),x=pop();stack.push_back(x!=b);break;}
   case 109:{auto b=pop(),x=pop();stack.push_back(x==b);break;}
   case 14:{
    auto base=pop();
    if(a<0||a>65535)throw std::runtime_error("member read range");
    deref(base);
    stack.push_back(deref(base+Word(a)));break;
   }
   case 67:case 68:{
    Word m=pop();
    float v[3];
    for(int j=2;j>=0;--j)v[j]=std::bit_cast<float>(pop());
    for(int i=0;i<3;i++){
     float x=op==67?std::bit_cast<float>(deref(m+12+i)):0.f;
     for(int j=0;j<3;j++)x+=v[j]*std::bit_cast<float>(deref(m+4*j+i));
     stack.push_back(std::bit_cast<Word>(x));
    }
    break;
   }
   case 70:case 71:case 72:case 73:{
    float left[16],right[16]={};
    Word rhs=0;
    if(op==70)rhs=pop();
    else if(op==72){
     for(int i=10;i>=0;i-=5)right[i]=std::bit_cast<float>(pop());
     right[15]=1;
    }else if(op==73){
     float v[3];
     for(int j=2;j>=0;--j)v[j]=std::bit_cast<float>(pop());
     float t=std::bit_cast<float>(pop()),c=std::cos(t),s=std::sin(t);
     float len=std::hypot(v[0],v[1],v[2]);
     if(!(len>0))throw std::runtime_error("invalid rotation axis");
     for(auto& x:v)x/=len;
     for(int i=0;i<3;++i)for(int j=0;j<3;++j)
      right[i+4*j]=(1-c)*v[i]*v[j]+(i==j?c:((i-j+3)%3==1?s:-s)*v[3-i-j]);
     right[15]=1;
    }
    else{
     for(int i=14;i>=12;--i)right[i]=std::bit_cast<float>(pop());
     for(int i=0;i<16;i+=5)right[i]=1;
    }
    auto lhs=pop(),dst=pop();
    for(int i=0;i<16;++i){
     left[i]=std::bit_cast<float>(deref(lhs+i));
     if(op==70)right[i]=std::bit_cast<float>(deref(rhs+i));
     deref(dst+i);
    }
    for(int i=0;i<16;++i){
     float v=0;
     for(int k=0;k<4;++k)v+=left[i%4+4*k]*right[4*(i/4)+k];
     deref(dst+i)=std::bit_cast<Word>(v);
    }
    break;
   }
   case 125:case 129:case 130:{
    float b=std::bit_cast<float>(pop()),x=std::bit_cast<float>(pop());
    stack.push_back(op==125?x>=b:op==129?x==b:x!=b);break;
   }
   case 13:{auto address=pop();stack.push_back(deref(address));break;}
   case 16:{
    if(stack.size()<2)throw std::runtime_error("store stack underflow");
    // Like OP18, leave the destination for chained assignment.
    const Word dst=stack[stack.size()-2];
    deref(dst)=stack.back();
    stack.pop_back();
    break;
   }
   case 17:{auto v=pop();auto address=pop();deref(address)=v;break;}
   case 31:for(int k=3;k>=0;--k)stack.push_back((Word(a)>>(8*k))&255);break;
   case 30:case 37:stack.push_back(a);break;
   case 120:case 121:case 122:case 123:{float b=std::bit_cast<float>(pop()),x=std::bit_cast<float>(pop());float r=op==120?x+b:op==121?x-b:op==122?x*b:x/b;stack.push_back(std::bit_cast<Word>(r));break;}
   case 15:{if(a<0||a>65536)throw std::runtime_error("block read size");auto src=pop();std::vector<Word> tmp;for(int i=0;i<a;++i)tmp.push_back(deref(src+i));stack.insert(stack.end(),tmp.begin(),tmp.end());break;}
   case 19:{if(a<0||a>65536)throw std::runtime_error("copy size");auto src=pop();if(stack.empty())throw std::runtime_error("copy destination missing");auto dst=pop();std::vector<Word> tmp;for(int i=0;i<a;++i)tmp.push_back(deref(src+i));for(int i=0;i<a;++i)deref(dst+i);for(int i=0;i<a;++i)deref(dst+i)=tmp[i];break;}
   case 18:{if(a<0||a>100000)throw std::runtime_error("array size");std::vector<Word> v(a);for(int i=a;i-->0;)v[i]=pop();if(stack.empty())throw std::runtime_error("array address missing");auto base=stack.back();for(int i=0;i<a;++i)deref(base+i)=v[i];break;}
   // Word 1838: DUP, load, SWAP, increment preserves the old pointer.
   case 35:{
    if(stack.empty())throw std::runtime_error("DUP stack underflow");
    const Word value=stack.back();
    stack.push_back(value);
    break;
   }
   case 36:{
    if(stack.size()<2)throw std::runtime_error("SWAP stack underflow");
    std::swap(stack.back(),stack[stack.size()-2]);
    break;
   }
   case 33:{
    auto& f=frames.back();
    if(stack.size()==f.base&&!f.locals.empty())f.locals.pop_back();
    else pop();
    break;
   }
   case 40:if(frames.size()>=256)throw std::runtime_error("call depth");frames.push_back({stack.size(),pc,{}});pc=target(a);break;
   case 41:{if(imports.contains(a)){const auto& name=imports.at(a);if(cubeCall(name)||renderCall(name)||hostCall(name))break;if(name=="V visGetFloatv(I,*F)"){
    auto dst=pop();
    auto input=pop();
    if(input==106&&(cubeMode||anyScene)){
     for(size_t i=0;i<spectrum.size();++i)deref(dst+i)=std::bit_cast<Word>(spectrum[i]);
     break;
    }
    if(input==105&&anyScene){for(int i=0;i<512;++i)deref(dst+i)=std::bit_cast<Word>(samples[samples.size()-512+i]);break;}
    if(input!=107)throw std::runtime_error("unknown vector input "+std::to_string(input));
    for(size_t i=0;i<samples.size();++i)deref(dst+i)=std::bit_cast<Word>(samples[i]);
    break;
   }
   if(name=="I visGetInt(I)"){
    if(pop()!=311)throw std::runtime_error("unknown visGetInt");
    stack.push_back(0);break;
   }
   if(name=="V texDestroy(I)"){auto h=pop();if(onTexDestroy)onTexDestroy(h);textures.erase(h);break;}
   if(name=="I texFromFloatArray(I,I,*F)"){
    auto ptr=pop(),h=pop(),w=pop();
    if(!w||!h||uint64_t(w)*h>1048576)throw std::runtime_error("float texture dimensions");
    std::vector<float> pixels;pixels.reserve(size_t(w)*h);
    for(size_t i=0;i<size_t(w)*h;++i){float v=std::bit_cast<float>(deref(ptr+Word(i)));pixels.push_back(std::isfinite(v)?v:0.f);}
    auto id=nextHandle++;textures[id]="float-array";
    if(onFloatTexture)onFloatTexture(id,w,h,pixels);
    stack.push_back(id);break;
   }
   if(name=="V shaderDestroy(I)"){shaders.erase(pop());break;}
   if(name=="F visGetFloat(I)"){
    auto id=pop();
    // Deterministic test settings, no live host.
    float v=0;
    switch(id){
     case 51:v=dt;break;
     case 60:v=float(state.at(209))/state.at(210);break;
     case 317:case 319:case 101:case 102:case 103:case 318:break;
     case 321:v=travelRate>0?travelRate:motion;break;
     case 113:v=motion;break;
     default:if(!anyScene)throw std::runtime_error("unknown scalar input "+std::to_string(id));
    }
    if(anyScene&&id>=101&&id<=103)v=level;
    stack.push_back(std::bit_cast<Word>(v));
    break;
   }
   if(name=="I texLoad(*I)"){
    const auto path=stringAt(pop());
    // Diagnostic handles only. No filesystem access or GPU allocation.
    const Word h=path.empty()?0:nextHandle++;
    if(h)textures.emplace(h,path);
    if(h&&onTexLoad)onTexLoad(path,h);
    if(!live)std::cout<<"STUB texLoad #"<<h<<" ["<<path<<"]\n";
    stack.push_back(h);
    break;
   }
   if(name=="F rand()"){float v=float(rng()>>8)*0x1p-24f;stack.push_back(std::bit_cast<Word>(v));break;}if(name=="I randint(I,I)"){auto hi=int32_t(pop()),lo=int32_t(pop());if(lo>hi)throw std::runtime_error("randint range");std::uniform_int_distribution<int32_t> dist(lo,hi);stack.push_back(Word(dist(rng)));break;}if(name=="*V malloc(I)"){auto n=pop();if(!n||n>1048576)throw std::runtime_error("malloc range");auto ptr=allocate(n);if(!live)std::cout<<"EXPERIMENTAL malloc words="<<n<<"\n";stack.push_back(ptr);break;}if(name=="V free(*V)"){auto ptr=pop();if(ptr)release(ptr);break;}if(name=="I vbCreate(I,I)"){auto count=pop(),type=pop();if(!count||count>1048576)throw std::runtime_error("vbCreate count range");auto h=nextHandle++;buffers.emplace(h,Buffer{type,count});if(!live)std::cout<<"STUB vbCreate #"<<h<<" type="<<type<<" count="<<count<<"\n";stack.push_back(h);break;}if(name=="*F vbLock(I)"){auto& b=buffers.at(pop());if(b.locked)throw std::runtime_error("already locked");if(!b.address){if((b.type<1||b.type>5)||b.count>131072)throw std::runtime_error("vertex layout not verified type="+std::to_string(b.type)+" count="+std::to_string(b.count));b.address=allocate(b.count*(b.type==1?5:b.type==2?6:b.type==5?15:b.type==4?12:8));}b.locked=true;stack.push_back(b.address);break;}if(name=="V vbUnLock(I)"){auto h=pop();auto& b=buffers.at(h);if(!b.locked)throw std::runtime_error("not locked");b.locked=false;capture(h,b);break;}if(name=="V vbDestroy(I)"){auto h=pop();auto b=buffers.at(h);if(b.locked)throw std::runtime_error("destroy locked buffer");if(b.address)release(b.address);buffers.erase(h);break;}if(name=="V assert(I)"){if(!pop())throw std::runtime_error("PUR3 assertion failed");break;}if(name=="V xmlString(*I,I,*I,*I)"){auto fallback=stringAt(pop());auto key=stringAt(pop());if(preset.contains(key))fallback=preset.at(key);if(anyScene&&getenv("XML_TRACE"))std::cerr<<"xmlString "<<key<<" = "<<fallback<<"\n";if(cubeMode&&key=="Model")fallback="data/cube_flat.t2n3v3";if(hasBump&&key=="Bump")fallback="bump";auto n=pop();auto dst=pop();if(!n||n>4096)throw std::runtime_error("xmlString capacity");for(size_t i=0;i<n;++i)deref(dst+i)=i<fallback.size()&&i+1<n?Word((unsigned char)fallback[i]):0;if(!live)std::cout<<"STUB xmlString "<<key<<" = "<<fallback<<"\n";break;}if(name=="I shaderLoad(*I,*I)"){auto fragment=stringAt(pop()),vertex=stringAt(pop());if(!vertex.ends_with(".glsl")||!fragment.ends_with(".glsl"))throw std::runtime_error("invalid shader names: "+vertex+" / "+fragment);auto h=nextHandle++;shaders.emplace(h,std::pair{vertex,fragment});if(!live)std::cout<<"STUB shaderLoad #"<<h<<" "<<vertex<<" / "<<fragment<<"\n";stack.push_back(h);break;}if(name=="F sin(F)"||name=="F cos(F)"||name=="F tan(F)"){float x=std::bit_cast<float>(pop());stack.push_back(std::bit_cast<Word>(name=="F sin(F)"?std::sin(x):name=="F cos(F)"?std::cos(x):std::tan(x)));break;}if(name=="F atan2(F,F)"||name=="F pow(F,F)"){float y=std::bit_cast<float>(pop()),x=std::bit_cast<float>(pop());stack.push_back(std::bit_cast<Word>(name=="F pow(F,F)"?std::pow(x,y):std::atan2(x,y)));break;}if(name=="I xmlInt(*I,I)"||name=="F xmlFloat(*I,F)"){auto fallback=pop();auto key=stringAt(pop());
     if(preset.contains(key)){const auto& s=preset.at(key);char* end=nullptr;
      if(name[0]=='F'){float f=std::strtof(s.c_str(),&end);if(end!=s.c_str())fallback=std::bit_cast<Word>(f);}
      else{auto v=std::strtoll(s.c_str(),&end,0);if(end!=s.c_str())fallback=Word(v);}}
     if(anyScene&&getenv("XML_TRACE"))std::cerr<<name<<" "<<key<<" default="<<int32_t(fallback)<<(preset.contains(key)?" preset="+preset.at(key):"")<<"\n";
     stack.push_back(fallback);break;}}if(!imports.contains(a)||imports.at(a)!="V setMatrix(I,*F[16])")throw std::runtime_error("unsupported external "+std::to_string(a)+(imports.contains(a)?" "+imports.at(a):""));auto base=pop(),kind=pop();if(kind>1)throw std::runtime_error("matrix type");auto& dest=kind?matrix:modelView;for(int i=0;i<16;++i)dest[i]=std::bit_cast<float>(deref(base+i));if(kind)captured=true;break;}
   case 34:{auto& f=frames.back();f.cleaned=true;if(a<0||stack.size()!=f.base)throw std::runtime_error("unsupported cleanup convention");if(size_t(a)<f.locals.size()){auto n=f.locals.size()-size_t(a);stack.insert(stack.end(),f.locals.begin(),f.locals.begin()+n);break;}auto n=size_t(a)-f.locals.size();if(n>stack.size())throw std::runtime_error("cleanup underflow");stack.resize(stack.size()-n);break;}
   case 42:{
    auto& frame=frames.back();
    if(!frame.cleaned && !frame.locals.empty() && stack.size()==frame.base){
     stack.insert(stack.end(),frame.locals.begin(),frame.locals.end());
    }
    auto ret=frames.back().ret;frames.pop_back();if(frames.empty())return;pc=ret;break;}
   case 43:pc=target(a);break;
   case 44:if(pop()==0)pc=target(a);break;
   case 45:if(pop()!=0)pc=target(a);break;
   default:throw std::runtime_error("unsupported opcode "+std::to_string(op));}
   }catch(const std::exception& e){throw std::runtime_error("word PC "+std::to_string(at)+" opcode "+std::to_string(op)+": "+e.what());}
  }throw std::runtime_error("step limit");
 }
};
#if defined(ANY_SCENE)
#include "AnyScene.hpp"
#elif defined(PUR3_SCAN)
// Headless compatibility scanner supplies main.
#elif defined(FIRST_LIGHT)
#include "FirstLight.hpp"
#else
static void testStackOps(const VM& scene){
 VM t;
 t.code={35,Word(-1),42,0};
 t.run(0,{7,0xffffffffu});
 if(t.stack!=std::vector<Word>{7,0xffffffffu,0xffffffffu})throw std::runtime_error("DUP mismatch");
 std::cout<<"PASS OP35 DUP\n";
 t.code[0]=36;
 t.run(0,{7,9,11});
 if(t.stack!=std::vector<Word>{7,11,9})throw std::runtime_error("SWAP mismatch");
 std::cout<<"PASS OP36 SWAP\n";
 for(Word op:{35u,36u}){
  t.code[0]=op;
  for(Word n=0;n<op-34;++n){
   const std::vector<Word> args(n,42);
   try{t.run(0,args);}
   catch(const std::runtime_error& e){
    if(std::string(e.what()).ends_with("stack underflow") && t.stack==args)continue;
    throw;
   }
   throw std::runtime_error("underflow accepted");
  }
 }
 std::cout<<"PASS DUP/SWAP underflow\n";
 // Run the scene's copy function in isolation, including the empty branch.
 t.code=scene.code;
 const Word src=VM::globalTag+100,dst=VM::globalTag+120;
 for(std::string input:{"","A","R4!"}){
  t.deref(dst-1)=123;
  for(size_t i=0;i<=input.size();++i){
   t.deref(src+i)=Word(input[i]);
   t.deref(dst+i)=99;
  }
  t.deref(dst+input.size()+1)=456;
  t.run(1832,{dst,src});
  if(!t.stack.empty()||t.deref(dst-1)!=123||t.deref(dst+input.size()+1)!=456)
   throw std::runtime_error("copy bounds or stack mismatch");
  for(size_t i=0;i<=input.size();++i)
   if(t.deref(src+i)!=Word(input[i])||t.deref(dst+i)!=Word(input[i]))
    throw std::runtime_error("copy content mismatch");
 }
 std::cout<<"PASS original word 1832 string copy (empty, single, multiple)\n";
 // Decimal suffixes at powers of ten distinguish <= from < at PC 2002.
 for(int n:{0,1,2,9,10,11,100,-42}){
  t.deref(dst)='X';
  t.deref(dst+1)=0;
  t.run(1942,{dst,Word(n)});
  if(!t.stack.empty()||t.stringAt(dst)!="X"+std::to_string(n))
   throw std::runtime_error("decimal suffix mismatch for "+std::to_string(n));
 }
 std::cout<<"PASS original word 1942 decimal suffixes\n";
 t.code={30,0,114,1,30,3,114,1,42,0};
 t.run(0);
 if(t.stack!=std::vector<Word>{1,4})throw std::runtime_error("index addition");
 std::cout<<"PASS OP114 integer indices\n";

}
static void testStoreAndTexture(const VM& scene){
 VM t;
 const Word base=VM::globalTag+100;
 t.code={16,Word(-1),42,0};
 t.run(0,{7,base,99});
 if(t.stack!=std::vector<Word>{7,base}||t.deref(base)!=99)
  throw std::runtime_error("OP16 destination mismatch");
 std::cout<<"PASS OP16 retained address\n";
 for(auto args:{std::vector<Word>{},std::vector<Word>{base},std::vector<Word>{0,42}}){
  try{t.run(0,args);}
  catch(const std::runtime_error&){
   if(t.stack==args && t.deref(base)==99)continue;
   throw;
  }
  throw std::runtime_error("OP16 invalid store accepted");
 }
 std::cout<<"PASS OP16 invalid operands\n";
 // Execute the exact chained assignment, stopping before XML calls.
 t.code=scene.code;
 t.code.at(23456)=42;
 t.run(23440,{base,0,0});
 if(t.stack!=std::vector<Word>{base,0,0}||t.deref(base+12)!=Word(-1)
    ||t.deref(base+13)!=Word(-1))throw std::runtime_error("chained assignment");
 std::cout<<"PASS original word 23440 chained assignment\n";
 t.code={41,5188,42,0};
 t.imports=scene.imports;
 t.run(0,{base+30});
 if(t.stack!=std::vector<Word>{0}||!t.textures.empty())throw std::runtime_error("empty texture");
 t.deref(base+30)='X';
 t.run(0,{base+30});
 if(t.stack!=std::vector<Word>{1}||t.textures.at(1)!="X")throw std::runtime_error("texture handle");
 std::cout<<"PASS texLoad stub empty and named paths\n";
}

static void testCameraOps(){
 VM t;
 auto f=[](float v){return std::bit_cast<Word>(v);};
 t.code={64,Word(-1),42,0};
 t.run(0,{f(1),f(2),f(-3),f(2),f(1),f(4)});
 if(t.stack!=std::vector<Word>{f(-8)})throw std::runtime_error("dot product");
 t.code[0]=111;
 t.run(0,{6,3});
 if(t.stack!=std::vector<Word>{2})throw std::runtime_error("INTAND");
 std::cout<<"PASS OP64 dot product and OP111 bitwise AND\n";
 t.code[0]=84;
 t.run(0,{f(0),f(2),f(4),f(4),f(6),f(8),f(.25)});
 if(t.stack!=std::vector<Word>{f(1),f(3),f(5)})throw std::runtime_error("interp2");
 t.code[0]=85;
 for(float x:{0.f,.5f,1.f}){
  t.run(0,{f(-1),f(2),f(0), f(0),f(1),f(1), f(1),f(0),f(1), f(2),f(-1),f(0), f(x)});
  if(t.stack!=std::vector<Word>{f(x),f(1-x),f(1+.5f*x*(1-x))})
   throw std::runtime_error("interp4");
 }
 std::cout<<"PASS OP84 linear and OP85 experimental Catmull-Rom\n";
 t.code={10,0,74,Word(-1),10,0,10,0,10,20,10,23,10,26,75,Word(-1),42,0};
 t.globals[22]=f(3);t.globals[27]=f(1);
 t.run(0);
 for(int i=0;i<16;++i)
  if(std::bit_cast<float>(t.globals[i])!=(i==14?-3.f:i%5==0?1.f:0.f))
   throw std::runtime_error("lookAt translation");
 std::cout<<"PASS OP75 in-place lookAt\n";
 VM cast;
 cast.code={26,Word(-1),42,0};
 for(int n:{-12,0,1022}){
  cast.run(0,{Word(n)});
  if(cast.stack!=std::vector<Word>{std::bit_cast<Word>(float(n))})
   throw std::runtime_error("OP26 conversion");
 }
 std::cout<<"PASS OP26 signed int to float\n";
}
static void testGeometry(VM& t,const std::array<Word,512>& y,int frame){
 float peak=0;
 for(int i=0;i<512;++i){
  auto p=3638+3*i;
  if(std::bit_cast<float>(t.globals[p])!=i/256.f-1 || t.globals[p+1]!=y[i] || t.globals[p+2]!=0)
   throw std::runtime_error("sample position mismatch");
  peak=std::max(peak,std::abs(std::bit_cast<float>(y[i])));
 }
 if(!std::isfinite(peak)||(frame && peak<0.01f))throw std::runtime_error("flat waveform");
 std::cout<<"PASS 512 sample positions from synthetic input\n";
 auto b=t.buffers.at(t.globals.at(3547+2));
 if(b.type!=2||b.count!=4088||b.locked)throw std::runtime_error("N3V3 buffer");
 for(Word i=0;i<511;++i){
  auto at=[&](Word vertex,Word component){return t.deref(b.address+i*48+vertex*6+component);};
  float dx=1.f/256,dy=std::bit_cast<float>(y[i+1])-std::bit_cast<float>(y[i]);
  float k=0.02f/std::hypot(dx,dy);
  const float side[3]={dy*k,-dx*k,0};
  for(Word j=0;j<3;++j){
   float center=std::bit_cast<float>(t.globals[3638+3*(i+1)+j]);
   if(std::abs(std::bit_cast<float>(at(1,3+j))-(center-side[j]))>1e-6f ||
      std::abs(std::bit_cast<float>(at(6,3+j))-(center+side[j]))>1e-6f)
    throw std::runtime_error("ribbon width mismatch");
   if(at(2,3+j)!=t.globals[3638+3*(i+1)+j]||at(3,3+j)!=t.globals[3638+3*i+j])
    throw std::runtime_error("quad center mismatch");
  }
 }
 std::cout<<"PASS N3V3 geometry (4088 vertices, 1022 quads)\n";
}

int main(int argc,char**argv){try{
 if(argc!=2)throw std::runtime_error("usage: pur3-test oscilloscope.pur3s");
 std::ifstream f(argv[1],std::ios::binary);if(!f)throw std::runtime_error("open failed");VM vm;unsigned char b[4];while(f.read(reinterpret_cast<char*>(b),4))vm.code.push_back(Word(b[0])|(Word(b[1])<<8)|(Word(b[2])<<16)|(Word(b[3])<<24));if(f.gcount()!=0||vm.code.size()%2)throw std::runtime_error("unaligned file");
 vm.symbols();std::cout<<"Symbols: "<<vm.imports.size()<<" imports, "<<vm.exports.size()<<" exports\n";
 for(auto args:{std::array<float,4>{-1,1,-1,1},std::array<float,4>{2,6,3,11}}){std::vector<Word> words;for(float x:args)words.push_back(std::bit_cast<Word>(x));vm.run(886,words);if(!vm.captured||!vm.stack.empty())throw std::runtime_error("incomplete execution");float l=args[0],r=args[1],bottom=args[2],t=args[3];std::array<float,16> expected{2/(r-l),0,0,0,0,2/(t-bottom),0,0,0,0,-1,0,-(r+l)/(r-l),-(t+bottom)/(t-bottom),0,1};for(int i=0;i<16;++i)if(std::abs(vm.matrix[i]-expected[i])>1e-6f||!std::isfinite(vm.matrix[i]))throw std::runtime_error("matrix mismatch");std::cout<<"PASS setOrtho\n";}
 // Synthetic control-flow test: call a void function, store a local, branch on it.
 VM test;test.code={40,6,43,20,42,0,32,1,11,0,30,1,17,0,12,0,44,4,34,1,42,0};
 // The branch is not taken; return to caller then jump to its return.
 test.code[3]=4;test.run(0);if(!test.stack.empty())throw std::runtime_error("synthetic stack mismatch");std::cout<<"PASS synthetic call/store/branch\n";
 VM mem;mem.code={10,100,114,3,30,42,17,0,42,0};mem.run(0);if(mem.globals[103]!=42)throw std::runtime_error("global member mismatch");std::cout<<"PASS synthetic global member store\n";
 VM indirect;indirect.code={10,100,30,42,17,0,10,100,13,Word(-1),42,0};indirect.run(0);if(indirect.stack!=std::vector<Word>{42})throw std::runtime_error("indirect read mismatch");std::cout<<"PASS synthetic indirect read\n";
 VM cmp;cmp.code={30,2,30,3,108,0,30,3,30,3,109,0,30,3,30,2,110,0,42,0};cmp.run(0);if(cmp.stack!=std::vector<Word>{1,1,1})throw std::runtime_error("comparison mismatch");std::cout<<"PASS synthetic comparisons\n";
 VM ptr;ptr.code={32,1,11,0,30,42,17,0,11,0,40,16,42,0,42,0,12,Word(-1),13,0,30,1,100,0,11,Word(-1),33,0,42,0};ptr.run(0);if(ptr.stack.back()!=43)throw std::runtime_error("caller pointer mismatch");std::cout<<"PASS synthetic caller pointer\n";
 VM assertion;assertion.imports[1]="V assert(I)";assertion.code={30,0,41,1,42,0};bool rejected=false;try{assertion.run(0);}catch(const std::runtime_error&e){rejected=std::string(e.what()).find("PUR3 assertion failed")!=std::string::npos;}if(!rejected)throw std::runtime_error("assert regression");std::cout<<"PASS failed assertion rejected\n";
 VM copy;copy.code={10,10,30,11,30,22,18,2,33,0,10,11,10,10,19,2,10,11,15,2,42,0};copy.run(0);if(copy.stack!=std::vector<Word>{11,22}||copy.globals[11]!=11||copy.globals[12]!=22)throw std::runtime_error("block copy mismatch");std::cout<<"PASS overlapping block copy/read\n";
 VM div;div.code={30,32,30,8,103,0,42,0};div.run(0);if(div.stack!=std::vector<Word>{4})throw std::runtime_error("division mismatch");std::cout<<"PASS integer division\n";
 VM gt;gt.code={30,256,30,255,107,0,30,0,30,1,107,0,42,0};gt.run(0);if(gt.stack!=std::vector<Word>{1,0})throw std::runtime_error("greater comparison");std::cout<<"PASS greater comparison\n";
 VM h;auto address=h.allocate(2);h.deref(address+1)=42;if(h.deref(address+1)!=42)throw std::runtime_error("heap read");bool bounds=false;try{h.deref(address+2);}catch(const std::exception&){bounds=true;}if(!bounds)throw std::runtime_error("heap bounds");h.release(address);bounds=false;try{h.deref(address);}catch(const std::exception&){bounds=true;}if(!bounds)throw std::runtime_error("heap free");std::cout<<"PASS heap bounds and free\n";
 // Probe original init until an unsupported instruction is reached.
 VM random;random.imports={{1,"F rand()"},{2,"I randint(I,I)"}};random.code={41,1,30,Word(-3),30,3,41,2,42,0};for(int i=0;i<1000;++i){random.run(0);auto f=std::bit_cast<float>(random.stack.at(0));auto n=int32_t(random.stack.at(1));if(!(f>=0&&f<1)||n< -3||n>3)throw std::runtime_error("random range");}std::cout<<"PASS random API ranges\n";
 VM alloc;alloc.imports={{1,"*V malloc(I)"},{2,"V free(*V)"}};alloc.code={30,4,41,1,42,0};alloc.run(0);auto ptr2=alloc.stack.at(0);alloc.deref(ptr2+3)=42;alloc.code={30,ptr2,41,2,42,0};alloc.run(0);if(!alloc.heap.empty()||!alloc.stack.empty())throw std::runtime_error("malloc/free API");std::cout<<"PASS malloc/free API\n";
 // Original randomVector return pattern, with a nested caller and a preserved stack prefix.
 VM ret;ret.code={30,99,40,8,42,0,42,0,40,16,42,0,42,0,42,0,32,6,11,3,30,11,30,22,30,33,18,3,33,0,11,0,11,3,19,3,34,3,42,0};ret.run(0);if(ret.stack!=std::vector<Word>{99,11,22,33})throw std::runtime_error("structured return mismatch");std::cout<<"PASS nested structured return\n";
 VM real;real.code=vm.code;real.imports=vm.imports;real.run(666);if(real.stack.size()!=3)throw std::runtime_error("original vector return size");for(auto w:real.stack){auto x=std::bit_cast<float>(w);if(!std::isfinite(x)||x< -1||x>=1)throw std::runtime_error("original vector range");}std::cout<<"PASS original randomVector return\n";
 VM identity;identity.code={10,100,74,Word(-1),10,100,15,16,42,0};identity.run(0);if(identity.stack.size()!=16)throw std::runtime_error("identity size");for(int i=0;i<16;++i)if(identity.stack[i]!=std::bit_cast<Word>(i%5==0?1.0f:0.0f))throw std::runtime_error("identity matrix mismatch");std::cout<<"PASS OP74 identity matrix\n";
 VM identityLocal;identityLocal.code={32,16,11,0,74,Word(-1),11,0,15,16,42,0};identityLocal.run(0);if(identityLocal.stack!=identity.stack)throw std::runtime_error("local identity mismatch");std::cout<<"PASS OP74 local identity matrix\n";
 testStackOps(vm);
 testStoreAndTexture(vm);
 vm.trace=true;vm.initialize();std::cout<<"PASS startup global initialization\n";if(vm.stringAt(VM::globalTag|2513)!="vSimple.glsl"||vm.stringAt(VM::globalTag|2526)!="fTexColor.glsl")throw std::runtime_error("shader string regression");std::cout<<"PASS original shader strings\n";
 try{vm.run(vm.exports.at("V init()"));}
 catch(...){for(auto& line:vm.history)std::cerr<<line<<'\n';throw;}
 if(!vm.stack.empty()||!vm.frames.empty())throw std::runtime_error("init stack imbalance");
 unsigned quads=0,waves=0;
 for(const auto& item:vm.buffers){
  const auto& b=item.second;
  if(b.locked)throw std::runtime_error("buffer still locked");
  if(b.type==3 && b.count==4 && b.address)++quads;
  if(b.type==0 && b.count==512)++waves;
 }
 if(quads!=3||waves!=1||vm.shaders.size()!=6)throw std::runtime_error("init resources mismatch");
 std::cout<<"PASS original init (stub APIs, balanced stack, 6 shaders, 4 buffers)\n";
 testCameraOps();
 vm.trace=false;
 std::array<Word,512> previous{};
 std::array<Word,16> camera{};
#ifdef PUR3_GL
 vm.gl.init();
#endif
 for(int frame=0;frame<3;++frame){
  for(size_t i=0;i<vm.samples.size();++i)
   vm.samples[i]=0.5f*std::sin(float(i)*(0.065f+frame*.009f));
  std::array<Word,512> y{};
  for(int i=0;i<512;++i)y[i]=vm.globals.at(2863+i);
  vm.run(vm.exports.at("V step()"));
  if(!vm.stack.empty()||!vm.frames.empty())throw std::runtime_error("step stack imbalance");
  if(frame && previous==y)throw std::runtime_error("unchanged waveform");
  previous=y;
  std::array<Word,16> current{};
  for(int i=0;i<16;++i){
   current[i]=vm.globals.at(3552+i);
   if(!std::isfinite(std::bit_cast<float>(current[i])))throw std::runtime_error("camera nonfinite");
  }
  if(current[15]!=std::bit_cast<Word>(1.f) || current==camera)
   throw std::runtime_error("camera state mismatch");
  camera=current;
  for(int i=0;i<3;++i)for(int j=0;j<3;++j){
   float dot=0;
   for(int k=0;k<3;++k)dot+=std::bit_cast<float>(camera[i+4*k])*std::bit_cast<float>(camera[j+4*k]);
   if(std::abs(dot-float(i==j))>1e-5f)throw std::runtime_error("camera basis");
  }
  testGeometry(vm,y,frame);
  if(!frame)continue; // Filter warmup.
  const int i=frame-1;
  vm.trace=true;
  vm.draws=vm.passes=0;
  try{vm.run(vm.exports.at("V render()"));}
  catch(...){for(auto& line:vm.history)std::cerr<<line<<'\n';throw;}
  vm.trace=false;
  if(!vm.stack.empty()||!vm.frames.empty()||!vm.targets.empty()||vm.passes!=2||
     vm.draws!=unsigned(4+i)||vm.textures.size()!=2)
   throw std::runtime_error("render lifecycle mismatch");
  std::cout<<"PASS original render "<<i+1<<" (balanced, two targets, "<<vm.draws<<" draws)\n";
 }
 std::cout<<"PASS original step x3 (background, camera, changing waveform, balanced stacks)\n";
#ifdef PUR3_GL
 vm.gl.save();
#endif

 }catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}

#endif
