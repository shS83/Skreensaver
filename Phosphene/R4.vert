#version 120
uniform int id;
uniform vec4 frame,audio;
varying vec3 pos;
varying vec3 color;
varying vec2 coord;
mat2 rot(float a){return mat2(cos(a),sin(a),-sin(a),cos(a));}
vec2 unit(float a){return vec2(cos(a),sin(a));}
void main(){
 float t=frame.y,s=frame.z,b=audio.x,m=audio.y,h=audio.z;
 float u=gl_Vertex.x,v=gl_Vertex.y,k=gl_Vertex.z;
 float a=u*6.28318530718,j=v*6.28318530718;
 vec2 p=vec2(0.);
 coord=vec2(u,k);
 color=vec3(1.);
 if(id==4||id==42){
  float channel=abs(k)-1.;
  float r=.49+.23*v+sign(k)*.009;
  if(id==4)p=unit(a)*r;
  else p=vec2((u-.5)*2.65,(channel-.5)*.64+.43*v+.011*sign(k));
  color=channel>.5?vec3(.11,1.3,1.75):vec3(1.65,.12,.87);
  coord.y=sign(k);
 }else if(id==2||id==3||id==19||id==26||id==39||id==41){
  float age=fract(s*.39+v*12.73),angle=j+1.5*s;
  float width=(.003+.013*u*u)*(.9+h);
  vec2 dir=unit(angle);
  if(id==2||id==39){
   float travel=age+u*.14;
   if(id==2){
    p=vec2(3.9*(travel-.58),.7*sin(j*9.+travel*3.+s)+.13*sin(14.*travel+j));
    p.y+=width*k;
   }else{
    dir=unit(j+age*.4);
    p=dir*travel*(1.3+b)+vec2(-dir.y,dir.x)*k*width;
    p.y-=.42*travel*travel;
   }
   color=mix(vec3(.12,.34,1.),vec3(.25,1.55,1.8),u)*(1.-age*.73);
  }else if(id==41){
   p=vec2(1.45*sin(j*7.+s*.36),.79*cos(j*5.-s*.58))+.135*vec2(u*2.-1.,k);
  }else{
   float r=.08+u*(.70+.14*b);
   if(id==3)angle+=u*(2.5+.45*sin(s))+m*.66;
   if(id==26){angle+=.78*sin(5.*u+s);r*=.83+.24*cos(j*3.+s);}
   if(id==19){angle+=sin(7.*u+j+t)*.55;r*=.72+.35*cos(j+t);width*=.38;}
   p=unit(angle)*(r+.046*sin(8.*u+t+j))+unit(angle+1.57)*width*k;
   if(id==26)color=vec3(.12,1.,.51)+u*vec3(.46,.51,.28);
   else color=mix(vec3(.17,.25,1.4),vec3(.42,1.7,1.6),u);
   if(id==19)color*=.55+.45*sin(146.*u+j+t*8.);
  }
  if(id!=41)color*=.4+u*u*1.6;
 }else{
  vec3 q=gl_Vertex.xyz;
  if(id==15)q=vec3(-q.x,q.z,q.y);
  if(id==22){
   q.xz=rot(.86*sin(s*1.7))*q.xz;
   q.xy*=.69+.14*sin(3.*s);
   q.xy+=.39*unit(1.7*s);
  }
  float twist=(id==15?.12:id==14?1.7:.68)*sin(s+q.y*2.7+m);
  q.xz=rot(id==15?twist*.36:twist)*q.xz;
  if(id==14)q*=1.+.2*sin(7.*q.x+s*2.)*cos(5.*q.z+t);
  q.yz=rot(id==15?-.15:.88*sin(.8*s))*q.yz;
  q.xz=rot(id==15?.6*sin(s):s)*q.xz;
  q.xy=rot(id==15?.13*sin(t):.48*s)*q.xy;
  pos=q;float z=3.65-q.z;
  gl_Position=vec4(q.xy*(2.13+.34*m)/vec2(frame.x,1.),z-2.,z);
  return;
 }
 pos=vec3(p,0.);
 gl_Position=vec4(p/vec2(frame.x,1.),0.,1.);
}
