// g++ -std=c++20 -O2 MetaballTest.cpp -o meta-test && ./meta-test
#define PUR3_SCAN
#include "Pur3VM.cpp"
#include <cassert>
int main(){
 VM vm;
 Word p=vm.allocate(5),data=vm.allocate(17*17*17),pos=vm.allocate(3),lut=vm.allocate(8);
 for(int i=0;i<3;i++){vm.deref(p+i)=17;vm.deref(pos+i)=std::bit_cast<Word>(8.f);}
 vm.deref(p+3)=data;vm.deref(p+4)=289;
 auto call=[&](const char* n,std::vector<Word> args){
  vm.stack=args;
  if(!vm.hostCall(n))throw std::runtime_error(n);
  assert(vm.stack.size()==size_t(n[0]=='I'));
  return vm.stack.empty()?0u:vm.stack.back();
 };
 auto count=[&](){return call("I mbTriangleCount(*MetaBallVolume)",{p});};
 call("V mbClear(*MetaBallVolume,I)",{p,Word(-1000)});
 assert(count()==0);
 call("V mbBall(*MetaBallVolume,*Vector3,F,I)",{p,pos,std::bit_cast<Word>(6250.f),2});
 Word n=count();assert(n>0&&n%3==0);
 Word out=vm.allocate(n*6);
 assert(call("I mbTriangulateN3V3(*MetaBallVolume,*N3V3,I)",{p,out,n})==n);
 for(auto v:vm.surface){
  float dot=0,len=0;
  for(int k=0;k<3;k++){dot+=v[k]*(v[k+3]-8);len+=v[k]*v[k];}
  assert(dot>0&&std::abs(len-1)<1e-4);
 }
 call("V mbLookupCreate(*MetaBallLookup,I)",{lut,4});
 call("V mbClear(*MetaBallVolume,I)",{p,Word(-40000)});
 call("V mbLookupBall(*MetaBallVolume,*MetaBallLookup,*Vector3,F,I)",{p,lut,pos,std::bit_cast<Word>(.75f),0});
 assert(count()>0);
 call("V mbLookupDestroy(*MetaBallLookup)",{lut});
 assert(vm.radii.empty());
 vm.release(out);assert(vm.allocate(n*6)==out);
 std::cout<<"PASS empty field, sphere, normals, lookup and buffer reuse\n";
}
