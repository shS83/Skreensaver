// Included in VM. Restrict model reads to an in-memory mesh.
int cubeMode=0;
float wallPhase=0;
std::vector<Word> mesh;
std::array<float,512> spectrum{};
void prepareCube(int mode,const std::filesystem::path& path={}){
 cubeMode=mode;
 if(!path.empty()&&std::filesystem::is_regular_file(path)){
  std::ifstream in(path,std::ios::binary|std::ios::ate);
  if(in.tellg()==1152){
   mesh.resize(288);in.seekg(0);
   if(!in.read(reinterpret_cast<char*>(mesh.data()),1152))throw std::runtime_error("model read");
   return;
  }
 }
 for(int axis=0;axis<3;++axis)for(int sign:{-1,1})for(int idx:{0,1,2,0,2,3}){
  float u=(idx==1||idx==2),v=(idx>=2);
  float a[8]={u,v};
  a[2+axis]=a[5+axis]=sign;
  a[5+(axis+1)%3]=(2*u-1)*sign;
  a[5+(axis+2)%3]=2*v-1;
  for(float n:a)mesh.push_back(std::bit_cast<Word>(n));
 }
}
bool cubeCall(const std::string& n){
 if(!cubeMode)return false;
 if(n=="I fileSize(*I)"||n=="V fileRead(*I,*V,I,I)"){
  bool read=n[0]=='V';
  Word count=read?pop():0,offset=read?pop():0,dst=read?pop():0;
  if(stringAt(pop())!="data/cube_flat.t2n3v3")throw std::runtime_error("unexpected cube model");
  if(!read)stack.push_back(mesh.size());
  else{
   if(uint64_t(offset)+count>mesh.size())throw std::runtime_error("model range");
   for(Word i=0;i<count;++i)deref(dst+i)=mesh[offset+i];
  }
 }else if(n=="V print(*I,F)"){pop();pop();}
 else if(n=="I jsInt(*I)"){pop();stack.push_back(0);}
 else if(n=="V jsExec(*I)"){pop();}
 else if(n=="I xmlInt(*I,I)"||n=="F xmlFloat(*I,F)"){
  Word v=pop();auto key=stringAt(pop());
  if(key=="CubeSpectrumType")v=cubeMode;
  if(key=="CubeSpectrumStretch")v=cubeMode==2?0:1;
  if(key=="TunnelX")v=16;
  if(key=="TunnelY")v=32;
  if(key=="SpectrumSpeed")v=std::bit_cast<Word>(.75f);
  stack.push_back(v);
 }else return false;
 return true;
}
