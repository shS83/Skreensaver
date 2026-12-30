#pragma once
#include <cstring>
#include <cctype>
#include <initializer_list>
#include <string_view>
namespace preview {
extern "C" {
void glPushAttrib(unsigned);
void glPopAttrib();
void glPushMatrix();
void glPopMatrix();
void glGetIntegerv(unsigned,int*);
}
inline float presetLabel(int w,int h,std::initializer_list<std::string_view> lines,float top,float alpha=1){
 if(w<1||h<=top||!lines.size())return top;
 size_t longest=0;
 for(auto line:lines)longest=std::max(longest,line.size());
 if(!longest)return top;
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
 float rows=16.f+11.f*(lines.size()-1);
 float s=std::min({float(std::max(2,(h+180)/360)),w/(6.f*longest+24),(h-top)/(rows+4)});
 float mid=w*.5f,half=(6*longest-1)*s*.5f+9*s;
 float height=rows*s,r=lines.size()==1?8*s:4*s;
 int program=0,units=1;
 glGetIntegerv(0x8B8D,&program);glGetIntegerv(0x84E2,&units);
 glPushAttrib(0xfffff);glUseProgram(0);
 for(int i=0;i<units;i++){glActiveTexture(0x84c0+i);glDisable(0xde1);}
 glDisable(0xb71);glEnable(0xbe2);glBlendFunc(0x302,0x303);glDisable(0xb44);
 glMatrixMode(0x1701);glPushMatrix();glLoadIdentity();
 glMatrixMode(0x1700);glPushMatrix();glLoadIdentity();
 auto point=[&](float x,float y){float p[]={2*x/w-1,1-2*y/h,0};glVertex3fv(p);};
 glColor4f(0,0,0,.75f*alpha);glBegin(6);point(mid,top+height/2);
 for(int corner=0;corner<4;corner++){
  float cx=mid+(corner<2?1:-1)*(half-r);
  float cy=top+((corner==0||corner==3)?r:height-r);
  for(int i=0;i<=16;i++){
   float a=(corner-1+i/16.f)*1.57079633f;
   point(cx+r*std::cos(a),cy+r*std::sin(a));
  }
 }
 point(mid+half-r,top);glEnd();
 float y=std::round(top+4.5f*s);
 glColor4f(1,1,1,alpha);glBegin(7);
 for(auto line:lines){
  float x=std::round(mid-(6.f*line.size()-1)*s*.5f);
  for(unsigned char c:line){
   auto k=chars.find(char(std::toupper(c)));
   if(k==std::string::npos)k=chars.size()-1;
   for(int i=0;i<5;i++)for(int j=0;j<7;j++)if(font[k][i]&(1<<j)){
    float a=x+i*s,b=y+j*s;
    point(a,b);point(a,b+s);point(a+s,b+s);point(a+s,b);
   }
   x+=6*s;
  }
  y+=11*s;
 }
 glEnd();glPopMatrix();glMatrixMode(0x1701);glPopMatrix();
 glPopAttrib();glUseProgram(program);
 return top+height+4*s;
}
}
