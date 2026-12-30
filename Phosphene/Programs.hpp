// Included in namespace preview. Context lifetime owns the GL objects.
extern "C" {
U glCreateShader(U);
void glShaderSource(U,int,const char*const*,const int*);
void glCompileShader(U);
void glGetShaderiv(U,U,int*);
void glGetShaderInfoLog(U,int,int*,char*);
U glCreateProgram();
void glAttachShader(U,U);
void glLinkProgram(U);
void glGetProgramiv(U,U,int*);
void glGetProgramInfoLog(U,int,int*,char*);
void glDeleteShader(U);
void glUseProgram(U);
void glNormal3fv(const float*);
}
struct Programs{
 std::map<U,U> ids;
 U compile(const std::filesystem::path& path,U type){
  std::ifstream in(path);
  if(!in)throw std::runtime_error("Missing GLSL file "+path.string());
  std::ostringstream text;text<<in.rdbuf();
  std::string source=text.str();
  const char* p=source.c_str();
  U shader=glCreateShader(type);
  glShaderSource(shader,1,&p,nullptr);glCompileShader(shader);
  int ok=0;glGetShaderiv(shader,0x8b81,&ok);
  if(!ok){
   char log[2048]={};glGetShaderInfoLog(shader,sizeof(log),nullptr,log);
   throw std::runtime_error(path.string()+" "+log);
  }
  return shader;
 }
 template<class Map> void load(const std::filesystem::path& dir,const Map& names){
  for(const auto& [id,pair]:names){
   U v=compile(dir/pair.first,0x8b31),f=compile(dir/pair.second,0x8b30);
   U prog=glCreateProgram();glAttachShader(prog,v);glAttachShader(prog,f);
   glLinkProgram(prog);glDeleteShader(v);glDeleteShader(f);
   int ok=0;glGetProgramiv(prog,0x8b82,&ok);
   if(!ok){
    char log[2048]={};glGetProgramInfoLog(prog,sizeof(log),nullptr,log);
    throw std::runtime_error(std::string("GLSL link ")+log);
   }
   ids[id]=prog;
  }
  // Procedural environment texture for the empty XML texture setting.
  std::vector<unsigned char> img(256*256*3);
  for(int j=0;j<256;++j)for(int i=0;i<256;++i){
   const float k=.5f+.5f*std::cos(.07f*i+.05f*j);
   int ix=3*(256*j+i);img[ix]=85+160*k;img[ix+1]=230-165*k;img[ix+2]=255;
  }
  glGenTextures(1,&env);glBindTexture(0xde1,presetEnv?presetEnv:env);
  glTexImage2D(0xde1,0,0x8051,256,256,0,0x1907,0x1401,img.data());
  glTexParameteri(0xde1,0x2801,0x2601);
  std::cout<<"Linked "<<ids.size()<<" local GLSL programs\n";
 }
 U env=0, presetEnv=0;
 bool draw(U id,const std::vector<float>& data,int stride,U count,U active){
  if(ids.empty())return false;
  if(stride==6){
   glBindTexture(0xde1,presetEnv?presetEnv:env);glColor4f(1,1,1,1);
  }
  glUseProgram(ids.at(id));
  glBegin(7);
  for(U i=0;i<count;++i){
   const float* p=data.data()+i*stride;
   if(stride==12){glTexCoord2fv(p);glColor4f(p[2],p[3],p[4],p[5]);}
   else if(stride==8)glTexCoord2fv(p);
   else if(!active){
    float k=p[2]>.5f?1.f:.25f;glColor4f(k,k,k,1);
   }
   glNormal3fv(p+stride-6);glVertex3fv(p+stride-3);
  }
  glEnd();glUseProgram(0);check(!glGetError(),"GLSL draw");return true;
 }
};
