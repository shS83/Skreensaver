// Windows opengl32 exports only GL 1.1. Resolve newer calls after SDL creates the context.
#include <stdexcept>
#include <string>
extern "C" void* SDL_GL_GetProcAddress(const char*);
using U=unsigned;
template<class T> static T loadGL(const char* name){
 auto p=SDL_GL_GetProcAddress(name);
 if(!p)throw std::runtime_error(std::string("OpenGL function unavailable: ")+name);
 return reinterpret_cast<T>(p);
}
extern "C" int glGetUniformLocation(unsigned a, const char* b){
 static auto call=loadGL<decltype(&glGetUniformLocation)>("glGetUniformLocation");
 return call(a,b);
}
extern "C" void glUniform1f(int a, float b){
 static auto call=loadGL<decltype(&glUniform1f)>("glUniform1f");
 return call(a,b);
}
extern "C" void glUniform2f(int a, float b, float c){
 static auto call=loadGL<decltype(&glUniform2f)>("glUniform2f");
 return call(a,b,c);
}
extern "C" void glUniform4f(int a, float b, float c, float d, float e){
 static auto call=loadGL<decltype(&glUniform4f)>("glUniform4f");
 return call(a,b,c,d,e);
}
extern "C" void glDeleteProgram(U a){
 static auto call=loadGL<decltype(&glDeleteProgram)>("glDeleteProgram");
 return call(a);
}
extern "C" void glClampColor(U a, U b){
 static auto call=loadGL<decltype(&glClampColor)>("glClampColor");
 return call(a,b);
}
extern "C" void glBindFramebuffer(U a, U b){
 static auto call=loadGL<decltype(&glBindFramebuffer)>("glBindFramebuffer");
 return call(a,b);
}
extern "C" void glGenFramebuffers(int a, U* b){
 static auto call=loadGL<decltype(&glGenFramebuffers)>("glGenFramebuffers");
 return call(a,b);
}
extern "C" void glGenRenderbuffers(int a, U* b){
 static auto call=loadGL<decltype(&glGenRenderbuffers)>("glGenRenderbuffers");
 return call(a,b);
}
extern "C" void glBindRenderbuffer(U a, U b){
 static auto call=loadGL<decltype(&glBindRenderbuffer)>("glBindRenderbuffer");
 return call(a,b);
}
extern "C" void glRenderbufferStorage(U a, U b, int c, int d){
 static auto call=loadGL<decltype(&glRenderbufferStorage)>("glRenderbufferStorage");
 return call(a,b,c,d);
}
extern "C" void glFramebufferRenderbuffer(U a, U b, U c, U d){
 static auto call=loadGL<decltype(&glFramebufferRenderbuffer)>("glFramebufferRenderbuffer");
 return call(a,b,c,d);
}
extern "C" void glDeleteRenderbuffers(int a, const U* b){
 static auto call=loadGL<decltype(&glDeleteRenderbuffers)>("glDeleteRenderbuffers");
 return call(a,b);
}
extern "C" void glDeleteFramebuffers(int a, const U* b){
 static auto call=loadGL<decltype(&glDeleteFramebuffers)>("glDeleteFramebuffers");
 return call(a,b);
}
extern "C" void glFramebufferTexture2D(U a, U b, U c, U d, int e){
 static auto call=loadGL<decltype(&glFramebufferTexture2D)>("glFramebufferTexture2D");
 return call(a,b,c,d,e);
}
extern "C" U glCheckFramebufferStatus(U a){
 static auto call=loadGL<decltype(&glCheckFramebufferStatus)>("glCheckFramebufferStatus");
 return call(a);
}
extern "C" U glCreateShader(U a){
 static auto call=loadGL<decltype(&glCreateShader)>("glCreateShader");
 return call(a);
}
extern "C" void glShaderSource(U a, int b, const char*const* c, const int* d){
 static auto call=loadGL<decltype(&glShaderSource)>("glShaderSource");
 return call(a,b,c,d);
}
extern "C" void glCompileShader(U a){
 static auto call=loadGL<decltype(&glCompileShader)>("glCompileShader");
 return call(a);
}
extern "C" void glGetShaderiv(U a, U b, int* c){
 static auto call=loadGL<decltype(&glGetShaderiv)>("glGetShaderiv");
 return call(a,b,c);
}
extern "C" void glGetShaderInfoLog(U a, int b, int* c, char* d){
 static auto call=loadGL<decltype(&glGetShaderInfoLog)>("glGetShaderInfoLog");
 return call(a,b,c,d);
}
extern "C" U glCreateProgram(){
 static auto call=loadGL<decltype(&glCreateProgram)>("glCreateProgram");
 return call();
}
extern "C" void glAttachShader(U a, U b){
 static auto call=loadGL<decltype(&glAttachShader)>("glAttachShader");
 return call(a,b);
}
extern "C" void glLinkProgram(U a){
 static auto call=loadGL<decltype(&glLinkProgram)>("glLinkProgram");
 return call(a);
}
extern "C" void glGetProgramiv(U a, U b, int* c){
 static auto call=loadGL<decltype(&glGetProgramiv)>("glGetProgramiv");
 return call(a,b,c);
}
extern "C" void glGetProgramInfoLog(U a, int b, int* c, char* d){
 static auto call=loadGL<decltype(&glGetProgramInfoLog)>("glGetProgramInfoLog");
 return call(a,b,c,d);
}
extern "C" void glDeleteShader(U a){
 static auto call=loadGL<decltype(&glDeleteShader)>("glDeleteShader");
 return call(a);
}
extern "C" void glUseProgram(U a){
 static auto call=loadGL<decltype(&glUseProgram)>("glUseProgram");
 return call(a);
}
extern "C" void glUniform4fv(int a, int b, const float* c){
 static auto call=loadGL<decltype(&glUniform4fv)>("glUniform4fv");
 return call(a,b,c);
}
extern "C" void glActiveTexture(U a){
 static auto call=loadGL<decltype(&glActiveTexture)>("glActiveTexture");
 return call(a);
}
extern "C" void glMultiTexCoord3fv(U a, const float* b){
 static auto call=loadGL<decltype(&glMultiTexCoord3fv)>("glMultiTexCoord3fv");
 return call(a,b);
}
extern "C" void glGenerateMipmap(U a){
 static auto call=loadGL<decltype(&glGenerateMipmap)>("glGenerateMipmap");
 return call(a);
}
extern "C" void glUniform1i(int a, int b){
 static auto call=loadGL<decltype(&glUniform1i)>("glUniform1i");
 return call(a,b);
}
