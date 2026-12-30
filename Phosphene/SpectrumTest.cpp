#define PUR3_SCAN
#include "Pur3VM.cpp"
#include "Spectrum.hpp"
int main(int argc,char** argv)try{
 if(argc!=2)throw std::runtime_error("Expected cube_spectrum.pur3s");
 for(int bin:{2,40,300}){
  Spectrum fft;std::array<float,4096> x{};std::array<float,512> y{};
  for(int j=0;j<4096;++j)x[j]=.5f*std::sin(6.283185307*bin*j/2048);
  fft.update(x,y,1.f/24);
  int band=std::max_element(y.begin(),y.end())-y.begin();
  if(band/32!=(bin==2?0:bin==40?8:13))throw std::runtime_error("FFT band");
 }
 std::cout<<"PASS 3 FFT frequencies\n";
 for(int mode=1;mode<=3;++mode){
  VM v;v.live=true;v.prepareCube(mode);
  std::ifstream f(argv[1],std::ios::binary);
  v.code.resize(38808);
  if(!f.read((char*)v.code.data(),155232))throw std::runtime_error("scene size");
  v.symbols();v.initialize();v.run(v.exports.at("V init()"));
  if(v.globals[7373]!=Word(mode-1)||v.globals[7889]!=16||v.globals[7890]!=32)throw std::runtime_error("options");
  v.dt=.042f;
  for(int frame=0;frame<45;frame++){
   v.spectrum.fill(.25f+frame*.01f);
   v.run(v.exports.at("V step()"));
   v.draws=0;
   v.run(v.exports.at("V render()"));
   if(!v.stack.empty()||!v.targets.empty()||v.textures.size()>2)throw std::runtime_error("frame state");
  }
  if(v.draws!=67)throw std::runtime_error("row count "+std::to_string(v.draws));
  v.run(v.exports.at("V kill()"));
  if(!v.buffers.empty()||!v.heap.empty()||!v.stack.empty())throw std::runtime_error("cleanup");
  std::cout<<"PASS mode "<<mode<<" 45 frames, 32 history rows, cleanup\n";
 }
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
