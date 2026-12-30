#pragma once
struct Preset {std::string id,bg,fg,texture,bump,bgColor,mask;};
inline std::vector<Preset> readPresets(const std::filesystem::path& file,const std::string& scene){
 std::ifstream in(file);std::vector<Preset> out;std::string line;
 while(std::getline(in,line)){
  std::istringstream s(line);std::string name;Preset p;
  if(s>>name>>p.id>>p.bg>>p.fg>>p.texture>>p.bump>>p.bgColor>>p.mask && name==scene)out.push_back(p);
 }return out;
}
