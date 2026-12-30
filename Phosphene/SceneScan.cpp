#define PUR3_SCAN
#include "Pur3VM.cpp"
#include <algorithm>
int main(int argc,char** argv){
 if(argc!=2){std::cerr<<"usage: scene-scan scenes/bin\n";return 2;}
 std::vector<std::filesystem::path> paths;
 for(auto& p:std::filesystem::directory_iterator(argv[1]))
  if(p.path().extension()==".pur3s")paths.push_back(p.path());
 std::sort(paths.begin(),paths.end());
 std::cout<<"file\trecords\timports\tstage\tdraws\tresult\topcodes\texternals\tstubbed\n";
 for(const auto& path:paths){
  VM vm;vm.live=true;
  vm.assetRoot=std::filesystem::absolute(argv[1]).parent_path().parent_path();
  std::string stage="load",result="OK";
  std::map<Word,bool> ops,calls;
  try{
   std::ifstream in(path,std::ios::binary|std::ios::ate);
   auto size=in.tellg();
   if(size<8||size>16000000||size%8)throw std::runtime_error("invalid size");
   vm.code.resize(size/4);in.seekg(0);
   if(!in.read(reinterpret_cast<char*>(vm.code.data()),size))throw std::runtime_error("read failed");
   vm.symbols();
   for(size_t i=0;i<vm.code.size()-2&&i<vm.code.back();i+=2){
    ops[vm.code[i]]=true;if(vm.code[i]==41)calls[vm.code[i+1]]=true;
   }
   if(path.filename()=="cube_spectrum.pur3s"){
    vm.prepareCube(3);vm.dt=.05f;vm.spectrum.fill(.35f);
   }
   stage="startup";vm.initialize();
   for(std::string name:{"init","step","render","kill"}){
    stage=name;
    auto key="V "+name+"()";
    if(!vm.exports.contains(key)){if(name=="step"||name=="kill")continue;throw std::runtime_error("missing export "+name);}
    vm.run(vm.exports.at(key));
    if(!vm.stack.empty()||!vm.frames.empty())throw std::runtime_error("stack imbalance");
   }
   stage="complete";
  }catch(const std::exception& e){result=e.what();}
  std::cout<<path.filename().string()<<'\t'<<vm.code.size()/2<<'\t'<<vm.imports.size()<<'\t'<<stage<<'\t'<<vm.draws<<'\t'<<result<<'\t';
  for(auto [op,_]:ops)std::cout<<op<<' ';
  std::cout<<'\t';
  for(auto [id,_]:calls)std::cout<<(vm.imports.contains(id)?vm.imports.at(id):std::to_string(id))<<"; ";
  std::cout<<'\t';
  for(auto& [n,k]:vm.stubbed)std::cout<<n<<"; ";
  std::cout<<std::endl;
 }
}
