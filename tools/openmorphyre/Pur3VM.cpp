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
using Word=uint32_t;
struct VM {
 struct Frame {size_t base,ret; std::vector<Word> locals;};
 std::vector<Word> code,stack;
 std::vector<Frame> frames;
 std::array<float,16> matrix{};
 bool captured=false, trace=false, startup=false;
 size_t registration=0;
 std::mt19937 rng{0x50555233u};
 Word nextHandle=1;
 struct Buffer {Word type,count,address=0; bool locked=false;};
 std::map<Word,Buffer> buffers;
 void capture(Word h,const Buffer& b){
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
  std::cout<<"CAPTURE "<<name.str()<<".obj / .csv\n";
 }

 std::map<Word,std::vector<Word>> heap;
 Word heapNext=1;
 static constexpr Word heapTag=0x20000000u;
 Word allocate(Word n){if(!n||n>1048576||uint64_t(heapNext)+n>16777216)throw std::runtime_error("heap allocation range");Word a=heapTag|heapNext;heap.emplace(a,std::vector<Word>(n));heapNext+=n+1;return a;}
 void release(Word a){if(!heap.erase(a))throw std::runtime_error("invalid free");}
 Word& heapWord(Word a){auto it=heap.upper_bound(a);if(it==heap.begin())throw std::runtime_error("heap address range");--it;return it->second.at(a-it->first);}

 std::map<Word,std::pair<std::string,std::string>> shaders;
 std::string stringAt(Word addr){std::string out;for(unsigned i=0;i<4096;++i){auto c=deref(addr+i);if(!c)return out;if(c>127)throw std::runtime_error("invalid string word");out+=char(c);}throw std::runtime_error("unterminated string");}
 void initialize(){if(code.size()<2||code[code.size()-2]!=43||!registration)throw std::runtime_error("startup layout not recognized");auto start=target(code.back());if(start>=registration||code.at(start)!=5||code.at(start+2)!=3)throw std::runtime_error("startup metadata not recognized");std::fill(globals.begin(),globals.end(),0);startup=true;try{run(start+4);startup=false;}catch(...){startup=false;throw;}}
 std::map<int32_t,std::string> imports;
 std::map<std::string,size_t> exports;
 std::vector<Word> globals=std::vector<Word>(65536);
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
 void run(size_t pc,std::vector<Word> args={}){
  stack=std::move(args);frames={{stack.size(),0,{}}};captured=false;history.clear();
  for(int steps=0;steps<100000;++steps){if(startup&&pc==registration){if(!stack.empty())throw std::runtime_error("startup stack not empty");return;}size_t at=pc;auto op=code.at(pc++);auto a=std::bit_cast<int32_t>(code.at(pc++));
   if(trace){std::ostringstream o;o<<"PC "<<at<<" OP "<<op<<" ARG "<<a<<" stack="<<stack.size()<<" depth="<<frames.size();history.push_back(o.str());if(history.size()>32)history.pop_front();}
   try{switch(op){
   case 115:{auto index=int32_t(pop());auto base=pop();if(index<0||a<=0||uint64_t(index)*uint32_t(a)>0xfffff)throw std::runtime_error("indexed address range");auto dst=base+Word(index)*Word(a);deref(base);deref(dst);stack.push_back(dst);break;}
   case 114:{auto base=pop();if(!(base&globalTag)||a<0||uint64_t(base&~globalTag)+uint32_t(a)>=globals.size())throw std::runtime_error("experimental global member address range");stack.push_back(base+Word(a));break;}
   case 10:if(a<0||size_t(a)>=globals.size())throw std::runtime_error("global address range");stack.push_back(globalTag|Word(a));break;
   case 32:if(a<0||a>100000)throw std::runtime_error("frame size");frames.back().locals.resize(a);break;
   case 11:slot(a);stack.push_back(localTag|Word((frames.size()-1)<<20)|Word(a+524288));break;
   case 12:{auto v=slot(a);stack.push_back(v);break;}
   case 103:{auto b=int32_t(pop()),x=int32_t(pop());if(!b||(x==INT32_MIN&&b==-1))throw std::runtime_error("integer division range");stack.push_back(Word(x/b));break;}
   case 100:{auto b=pop(),x=pop();stack.push_back(x+b);break;}
   case 107:{auto b=int32_t(pop()),x=int32_t(pop());stack.push_back(x>b);break;}
   case 108:{auto b=int32_t(pop()),x=int32_t(pop());stack.push_back(x<b);break;}
   case 116:{auto addr=pop();deref(addr)+=Word(a);break;}
   case 110:{auto b=pop(),x=pop();stack.push_back(x!=b);break;}
   case 109:{auto b=pop(),x=pop();stack.push_back(x==b);break;}
   case 14:{auto base=pop();if(a<0||!(base&globalTag)||uint64_t(base&~globalTag)+uint32_t(a)>=globals.size())throw std::runtime_error("member read range");stack.push_back(deref(base+Word(a)));break;}
   case 13:{auto address=pop();stack.push_back(deref(address));break;}
   case 17:{auto v=pop();auto address=pop();deref(address)=v;break;}
   case 31:if(!startup)throw std::runtime_error("packed string outside startup not implemented");for(int k=3;k>=0;--k)stack.push_back((Word(a)>>(8*k))&255);break;
   case 30:case 37:stack.push_back(a);break;
   case 120:case 121:case 122:case 123:{float b=std::bit_cast<float>(pop()),x=std::bit_cast<float>(pop());float r=op==120?x+b:op==121?x-b:op==122?x*b:x/b;stack.push_back(std::bit_cast<Word>(r));break;}
   case 15:{if(a<0||a>65536)throw std::runtime_error("block read size");auto src=pop();std::vector<Word> tmp;for(int i=0;i<a;++i)tmp.push_back(deref(src+i));stack.insert(stack.end(),tmp.begin(),tmp.end());break;}
   case 19:{if(a<0||a>65536)throw std::runtime_error("copy size");auto src=pop();if(stack.empty())throw std::runtime_error("copy destination missing");auto dst=pop();std::vector<Word> tmp;for(int i=0;i<a;++i)tmp.push_back(deref(src+i));for(int i=0;i<a;++i)deref(dst+i);for(int i=0;i<a;++i)deref(dst+i)=tmp[i];break;}
   case 18:{if(a<0||a>100000)throw std::runtime_error("array size");std::vector<Word> v(a);for(int i=a;i-->0;)v[i]=pop();if(stack.empty())throw std::runtime_error("array address missing");auto base=stack.back();for(int i=0;i<a;++i)deref(base+i)=v[i];break;}
   case 33:pop();break;
   case 40:if(frames.size()>=256)throw std::runtime_error("call depth");frames.push_back({stack.size(),pc,{}});pc=target(a);break;
   case 41:{if(imports.contains(a)){auto name=imports.at(a);if(name=="F rand()"){float v=float(rng()>>8)*0x1p-24f;stack.push_back(std::bit_cast<Word>(v));break;}if(name=="I randint(I,I)"){auto hi=int32_t(pop()),lo=int32_t(pop());if(lo>hi)throw std::runtime_error("randint range");std::uniform_int_distribution<int32_t> dist(lo,hi);stack.push_back(Word(dist(rng)));break;}if(name=="*V malloc(I)"){auto n=pop();if(!n||n>1048576)throw std::runtime_error("malloc range");auto ptr=allocate(n);std::cout<<"EXPERIMENTAL malloc words="<<n<<"\n";stack.push_back(ptr);break;}if(name=="V free(*V)"){auto ptr=pop();if(ptr)release(ptr);break;}if(name=="I vbCreate(I,I)"){auto count=pop(),type=pop();if(!count||count>1048576)throw std::runtime_error("vbCreate count range");auto h=nextHandle++;buffers.emplace(h,Buffer{type,count});std::cout<<"STUB vbCreate #"<<h<<" type="<<type<<" count="<<count<<"\n";stack.push_back(h);break;}if(name=="*F vbLock(I)"){auto& b=buffers.at(pop());if(b.locked)throw std::runtime_error("already locked");if(!b.address){if(b.type!=3||b.count>131072)throw std::runtime_error("vertex layout not verified");b.address=allocate(b.count*8);}b.locked=true;stack.push_back(b.address);break;}if(name=="V vbUnLock(I)"){auto h=pop();auto& b=buffers.at(h);if(!b.locked)throw std::runtime_error("not locked");b.locked=false;capture(h,b);break;}if(name=="V vbDestroy(I)"){auto h=pop();auto b=buffers.at(h);if(b.locked)throw std::runtime_error("destroy locked buffer");if(b.address)release(b.address);buffers.erase(h);break;}if(name=="V assert(I)"){if(!pop())throw std::runtime_error("PUR3 assertion failed");break;}if(name=="V xmlString(*I,I,*I,*I)"){auto fallback=stringAt(pop());auto key=stringAt(pop());auto n=pop();auto dst=pop();if(!n||n>4096)throw std::runtime_error("xmlString capacity");for(size_t i=0;i<n;++i)deref(dst+i)=i<fallback.size()&&i+1<n?Word((unsigned char)fallback[i]):0;std::cout<<"STUB xmlString "<<key<<" = "<<fallback<<"\n";break;}if(name=="I shaderLoad(*I,*I)"){auto fragment=stringAt(pop()),vertex=stringAt(pop());if(!vertex.ends_with(".glsl")||!fragment.ends_with(".glsl"))throw std::runtime_error("invalid shader names: "+vertex+" / "+fragment);auto h=nextHandle++;shaders.emplace(h,std::pair{vertex,fragment});std::cout<<"STUB shaderLoad #"<<h<<" "<<vertex<<" / "<<fragment<<"\n";stack.push_back(h);break;}if(name=="F sin(F)"||name=="F cos(F)"||name=="F tan(F)"){float x=std::bit_cast<float>(pop());stack.push_back(std::bit_cast<Word>(name=="F sin(F)"?std::sin(x):name=="F cos(F)"?std::cos(x):std::tan(x)));break;}if(name=="F atan2(F,F)"||name=="F pow(F,F)"){float y=std::bit_cast<float>(pop()),x=std::bit_cast<float>(pop());stack.push_back(std::bit_cast<Word>(name=="F pow(F,F)"?std::pow(x,y):std::atan2(x,y)));break;}if(name=="I xmlInt(*I,I)"||name=="F xmlFloat(*I,F)"){auto fallback=pop();pop();stack.push_back(fallback);break;}}if(!imports.contains(a)||imports.at(a)!="V setMatrix(I,*F[16])")throw std::runtime_error("unsupported external "+std::to_string(a)+(imports.contains(a)?" "+imports.at(a):""));auto base=pop();if(pop()!=1)throw std::runtime_error("matrix type");for(int i=0;i<16;++i)matrix[i]=std::bit_cast<float>(deref(base+i));captured=true;break;}
   case 34:{auto& f=frames.back();if(a<0||size_t(a)<f.locals.size()||stack.size()!=f.base)throw std::runtime_error("unsupported cleanup convention");auto n=size_t(a)-f.locals.size();if(n>stack.size())throw std::runtime_error("cleanup underflow");stack.resize(stack.size()-n);break;}
   case 42:{auto ret=frames.back().ret;frames.pop_back();if(frames.empty())return;pc=ret;break;}
   case 43:pc=target(a);break;
   case 44:if(pop()==0)pc=target(a);break;
   case 45:if(pop()!=0)pc=target(a);break;
   default:throw std::runtime_error("unsupported opcode "+std::to_string(op));}
   }catch(const std::exception& e){throw std::runtime_error("word PC "+std::to_string(at)+" opcode "+std::to_string(op)+": "+e.what());}
  }throw std::runtime_error("step limit");
 }
};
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
 vm.trace=true;vm.initialize();std::cout<<"PASS startup global initialization\n";if(vm.stringAt(VM::globalTag|2513)!="vSimple.glsl"||vm.stringAt(VM::globalTag|2526)!="fTexColor.glsl")throw std::runtime_error("shader string regression");std::cout<<"PASS original shader strings\n";try{vm.run(vm.exports.at("V init()"));std::cout<<"init returned (experimental)\n";}catch(const std::exception&e){std::cout<<"init probe stopped: "<<e.what()<<'\n';for(auto& line:vm.history)std::cout<<line<<'\n';}
 }catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
