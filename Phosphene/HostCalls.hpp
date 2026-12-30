// Included in VM. Generic host calls shared by scanner and player.
std::filesystem::path assetRoot;          // local-r5; reads are limited to data/
std::filesystem::path logoModel; // Set by the player only for Your Logo.
std::map<std::string,std::vector<Word>> files;
const std::vector<Word>& dataFile(const std::string& name){
 auto it=files.find(name);if(it!=files.end())return it->second;
 const std::string path=name.find('/')==std::string::npos?"data/"+name:name;
 const std::filesystem::path rel(path);
 if(assetRoot.empty()||rel.is_absolute()||path.find("..")!=std::string::npos||!path.starts_with("data/"))
  throw std::runtime_error("file not allowed: "+name);
 const auto file=(!logoModel.empty()&&rel=="data/phosphene.t2n3v3")?logoModel:assetRoot/rel;
 std::ifstream in(file,std::ios::binary|std::ios::ate);
 if(!in)throw std::runtime_error("missing file: "+name);
 const auto size=in.tellg();
 if(size<0||size>16000000||size%4)throw std::runtime_error("bad file size: "+name);
 std::vector<Word> w(size/4);in.seekg(0);
 if(size&&!in.read(reinterpret_cast<char*>(w.data()),size))throw std::runtime_error("read failed: "+name);
 return files.emplace(name,std::move(w)).first->second;
}
std::map<std::string,unsigned> stubbed;   // calls accepted without real behaviour
#include "Metaballs.hpp"
bool hostCall(const std::string& n){
 if(n.starts_with("V mb")||n.starts_with("I mb"))return metaCall(n);
 if(n=="I fileSize(*I)")stack.push_back(dataFile(stringAt(pop())).size());
 else if(n=="V fileRead(*I,*V,I,I)"){
  Word count=pop(),offset=pop(),dst=pop();const auto& f=dataFile(stringAt(pop()));
  if(uint64_t(offset)+count>f.size())throw std::runtime_error("file range");
  for(Word i=0;i<count;++i)deref(dst+i)=f[offset+i];
 }else if(onUniform&&n.starts_with("V shaderUniform")){
  const int k=n[15]-'0';std::vector<float> v(k);
  for(int i=k;i-->0;)v[i]=std::bit_cast<float>(pop());
  onUniform(stringAt(pop()),v);
 }else{
  int args;
  if(n=="V print(*I,F)"||n=="V visSetInt(I,I)"||n=="V visSetFloat(I,F)"||n=="V shaderUniform1(*I,F)")args=2;
  else if(n=="V shaderUniform2(*I,F,F)")args=3;
  else if(n=="V shaderUniform4(*I,F,F,F,F)")args=5;
  else if(n=="V visRenderChildToScreen(I,F)")args=2;
  else if(n=="V visRenderChildToTexture(I,F,I,I)")args=4;
  else if(n=="V jsExec(*I)")args=1;
  else if(n=="I jsInt(*I)"){pop();stack.push_back(0);++stubbed[n];return true;}
  else if(n=="I visGetRenderedTexture()"){stack.push_back(0);++stubbed[n];return true;}
  else return false;
  while(args--)pop();
  ++stubbed[n];
 }
 return true;
}
