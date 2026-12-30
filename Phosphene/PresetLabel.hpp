#pragma once
#include <cstring>
#include <cctype>
namespace preview {
extern "C" {
void glPushAttrib(unsigned);
void glPopAttrib();
void glPushMatrix();
void glPopMatrix();
void glGetIntegerv(unsigned,int*);
}
inline void presetLabel(int w,int h,const std::string& id){
 if(w<1||h<1||id.empty())return;
 // Five columns per character, low bit at the top.
 static const std::string chars="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-. /()?";
 static const unsigned char font[][5]={
 {126,9,9,9,126},{127,73,73,73,54},{62,65,65,65,34},{127,65,65,34,28},
 {127,73,73,73,65},{127,9,9,9,1},{62,65,73,73,122},{127,8,8,8,127},
 {65,65,127,65,65},{32,64,65,63,1},{127,8,20,34,65},{127,64,64,64,64},
 {127,2,12,2,127},{127,4,8,16,127},{62,65,65,65,62},{127,9,9,9,6},
 {62,65,81,33,94},{127,9,25,41,70},{70,73,73,73,49},{1,1,127,1,1},
 {63,64,64,64,63},{31,32,64,32,31},{127,32,24,32,127},{99,20,8,20,99},
 {3,4,120,4,3},{97,81,73,69,67},
 {62,81,73,69,62},{0,66,127,64,0},{66,97,81,73,70},{33,65,69,75,49},
 {24,20,18,127,16},{39,69,69,69,57},{60,74,73,73,48},{1,113,9,5,3},
 {54,73,73,73,54},{6,73,73,41,30},
 {64,64,64,64,64},{8,8,8,8,8},{0,96,96,0,0},{0,0,0,0,0},
 {32,16,8,4,2},{0,28,34,65,0},{0,65,34,28,0},{2,1,81,9,6}};
 float s=std::min(float(std::max(2,(h+180)/360)),w/(6.f*id.size()+24));
 float half=(6*id.size()-1)*s*.5f,mid=w*.5f,top=std::round(8*s),r=8*s;
 int program=0,units=1;
 glGetIntegerv(0x8B8D,&program);glGetIntegerv(0x84E2,&units);
 glPushAttrib(0xfffff);glUseProgram(0);
 for(int i=0;i<units;i++){glActiveTexture(0x84c0+i);glDisable(0xde1);}
 glDisable(0xb71);glEnable(0xbe2);glBlendFunc(0x302,0x303);glDisable(0xb44);
 glMatrixMode(0x1701);glPushMatrix();glLoadIdentity();
 glMatrixMode(0x1700);glPushMatrix();glLoadIdentity();
 auto point=[&](float x,float y){float p[]={2*x/w-1,1-2*y/h,0};glVertex3fv(p);};
 glColor4f(0,0,0,.75f);glBegin(6);point(mid,top+r);
 for(int side:{1,-1})for(int i=0;i<=32;i++){
  float a=(i/32.f-.5f)*3.14159265f;
  point(mid+side*(half+s+r*std::cos(a)),top+r+side*r*std::sin(a));
 }
 point(mid+half+s,top);glEnd();
 float x=std::round(mid-half),y=std::round(top+r-3.5f*s);
 glColor4f(1,1,1,1);glBegin(7);
 for(unsigned char c:id){
  auto k=chars.find(char(std::toupper(c)));
  if(k==std::string::npos)k=chars.size()-1;
  for(int i=0;i<5;i++)for(int j=0;j<7;j++)if(font[k][i]&(1<<j)){
   float a=x+i*s,b=y+j*s;
   point(a,b);point(a,b+s);point(a+s,b+s);point(a+s,b);
  }
  x+=6*s;
 }
 glEnd();glPopMatrix();glMatrixMode(0x1701);glPopMatrix();
 glPopAttrib();glUseProgram(program);
}
}
