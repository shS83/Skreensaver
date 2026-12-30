#version 120
uniform int id;
uniform vec4 frame,audio;
uniform sampler2D prev,art;
varying vec2 uv;
const float TAU=6.2831853;
mat2 rot(float a){return mat2(cos(a),sin(a),-sin(a),cos(a));}
vec2 unit(float a){return vec2(cos(a),sin(a));}
vec3 neon(float a){return .52+.5*cos(a+vec3(0.,2.15,4.35));}
vec3 tex(vec2 p){return texture2D(art,p).rgb;}
float hash(vec2 p){return fract(sin(dot(p,vec2(13.13,71.72)))*4375.61);}
vec2 warp(vec2 p,float t){
 for(int i=1;i<=4;i++){
  float n=float(i);
  p+=.29/n*sin(p.yx*(3.+n)+vec2(t,-t)+n*1.7);
  p=rot(.47)*p;
 }
 return p;
}
// Perspective grid of repeated boxes. March only the cube-field presets.
vec3 boxes(vec2 p,float t,float b){
 vec3 ray=normalize(vec3(p,1.42));
 vec3 origin=vec3(.51*sin(t),.36*cos(t),1.6*t);
 ray.xy=rot(.29*sin(t*.4))*ray.xy;
 float depth=2.2;
 for(int k=0;k<52;k++){
  vec3 v=origin+depth*ray;
  vec3 cell=floor(v/2.);
  vec3 q=mod(v,2.)-1.;
  float seed=hash(cell.xy+cell.z);
  q.xz=rot(seed*6.+t*.55)*q.xz;
  q.yz=rot(seed*3.+t*.4)*q.yz;
  vec3 e=abs(q)-(.21+.21*seed+.09*b);
  float d=length(max(e,0.))-.038;
  // Do not jump over a neighbouring grid cell with a different rotation.
  vec3 wall=(sign(ray)*1.-(mod(v,2.)-1.))/(ray+vec3(.000001));
  float bound=max(.015,min(wall.x,min(wall.y,wall.z))+.004);
  if(d<.006 && cell.z>floor((origin.z+2.6)/2.)){
   vec3 n=normalize(max(e,0.001));
   vec2 st=n.x>.6?q.yz:n.y>.6?q.xz:q.xy;
   float l=dot(n,vec3(.48,.97,.28));
   vec3 c=neon(t+7.*seed+3.*st.x+sin(7.*st.y));
   if(id==33)c=vec3(.1,2.,.38)*(.15+tex(st+vec2(seed,t*.41)).g);
   if(id==21)c=vec3(.78,.93,1.)*smoothstep(.26,.32,length(fract(st*7.)-.5));
   return c*(l+.19)*exp(-depth*.094);
  }
  depth+=cell.z<=floor((origin.z+2.6)/2.)?bound:min(d,bound);
  if(depth>19.)break;
 }
 return vec3(0.);
}
void main(){
 float t=frame.y,s=frame.z,dt=frame.w,b=audio.x,m=audio.y,h=audio.z;
 vec2 scale=vec2(frame.x,1.);
 vec2 p=(uv-.5)*2.*scale;
 float r=max(length(p),.001),a=atan(p.y,p.x+.00001);
 vec2 flow=.23*p+(.22+.31*m)*vec2(-p.y,p.x);
 vec3 c=vec3(0.);
 float decay=3.6;
 bool surface=true;
 if(id==1||id==34||id==35){
  vec2 q=warp(p*.76,s*.65);
  vec2 w=warp(q+vec2(.17*t,0.),-s*.4);
  float z=sin(w.x*6.+s)+cos(w.y*7.-t)+sin(4.*q.y+t);
  vec3 env=tex(.5+.34*sin(w*3.+z));
  c=env*(.32+.81*pow(.5+.5*cos(6.*z),4.));
  if(id==1)c=(.12+env)*neon(3.*z+.4*s)*1.75;
  if(id==35)c=c.bgr*vec3(.87,.94,1.18)+vec3(.24,.10,.01)*(.5+.5*sin(z*4.));
  c+=pow(.5+.5*sin(z*5.+s),24.)*.37;
 }else if(id==5||id==6||id==27){
  vec2 q=rot(.31*s)*p;
  if(id==6)q=warp(q,s*.55);
  float d=length(q);
  float ripple=sin(14.*d-3.*s+3.*sin(a*4.+t));
  q*=.72+.1*ripple+.09*b;
  c=tex(q*.5+.5)*(.45+.45*ripple+.4*b);
  if(id==27)c=neon(a*3.+r*7.+t)*(.18+c.g*1.55)*(.7+.5*ripple);
  c*=1.-smoothstep(.85,1.36,r);
  flow+=.38*p*ripple;decay=2.3;
 }else if(id==11||id==21||id==33){
  c=boxes(p,s,b);decay=14.;
 }else if(id==16){
  vec2 q=rot(s*.1)*p;
  vec2 cell=floor(q*13.);
  float z=hash(cell),d=length(fract(q*13.)-.5);
  c=neon(z*3.+t)*(.45+.55*sin(22.*r-4.*s+z*2.))*(1.-smoothstep(.14,.46,d));
  c+=tex(q*.5+.5)*.11+vec3(.19,.62,1.4)*exp(-7.*r)*(2.+b);
 }else if(id==24){
  vec2 q=p*vec2(.84,1.26);
  float d=length(q),u=atan(q.y,q.x+.0001);
  float iris=sin(80.*u+4.*sin(11.*u+s)+12.*d);
  c=neon(2.*d+s)*(.7+.3*iris)*smoothstep(.16+.09*b,.31+.09*b,d)*(1.-smoothstep(.51,.8,d));
  c+=vec3(.65,.12,.87)*exp(-34.*abs(r-.82-.12*sin(7.*a+s)));
 }else if(id==30||id==32){
  float f=0.;
  for(int i=0;i<9;i++){
   float n=float(i);
   vec2 center=vec2(1.19*sin(n*3.4+s*.6),.74*cos(n*4.31+s*.71));
   if(id==32)center=rot(s)*vec2(.63*cos(n*2.),.49*sin(n*3.+t));
   vec2 v=p-center;
   f+=(.044+b*.018)/(.006+dot(v,v));
  }
  vec2 normal=normalize(vec2(dFdx(f),dFdy(f))+vec2(.000001));
  vec3 tint=id==30?vec3(1.,.12,.025):vec3(.13,.5,1.1);
  c=smoothstep(.86,1.1,f)*(tex(normal*.32+.5)+tint*.21)*(.42+.64*abs(normal.x));
  c+=tint*exp(-7.*abs(f-1.1))*1.2;
 }else if(id==38){
  vec2 q=warp(p*.42,t*.51);
  float tooth=abs(fract(a*3./TAU+s*.12)-.5);
  float d=r-.53-.63*tooth-.18*sin(9.*a+s+q.x);
  c=(.4+tex(q))*vec3(.14,.68,1.33)*exp(-15.*abs(d))*(1.+2.*m);
 }else if((id>=7&&id<=10)||id==12||id==13||id==17||id==20||id==23||id==25||id==29||id==31||id==40||id==43){
  vec2 q=p-.16*unit(s*.7);
  if(id==43)q=vec2(abs(p.x)-.72,p.y)-.1*unit(s);
  if(id==10||id==17||id==20||id==31||id==40)q+=.14*sin(q.yx*6.+s);
  float u=atan(q.y,q.x+.00001),radius=max(length(q),.025);
  float sides=id==7?7.:id==8?15.:64.;
  float section=TAU/sides;
  float depth=1./(radius*cos(mod(u,section)-section*.5));
  float v=depth-.79*s;
  float twist=id==7?.14:id==8?3.4:id==9?1.4:.52;
  float angle=u+twist*sin(v*.87+s*.27);
  vec2 st=vec2(angle*3./TAU,v*.57);
  // Keep the angular texture gradient continuous across atan's branch cut.
  if(id>=7&&id<=9)st.x=.5+.48*cos(angle*3.);
  float ribs=.5+.5*cos(13.*v+3.*sin(4.*angle+s));
  float line=exp(-9.*abs(sin(6.*angle+2.*v)));
  c=tex(st)*(.33+.65*ribs)+.19*neon(angle*3.+v)*line;
  if(id==7)c*=.56+neon(3.*u+t);
  if(id==8)c=(c+.15)*neon(5.*angle+2.*s+3.*v)*1.46;
  if(id==9)c=pow(c,vec3(1.6))*1.6+.21*neon(v*3.+t);
  if(id==10)c=tex(st+.27*sin(st.yx*5.+s))*neon(2.*v+t)*1.8;
  if(id==12||id==13){
   vec2 w=warp(unit(angle)*1.25+v*.29,s*.52);
   c=neon(w.x*6.+w.y*2.+t)*(.28+.7*ribs);
   if(id==12)c=pow(1.-clamp(c,0.,1.),vec3(3.));
  }
  if(id==17)c+=neon(v*3.+s)*pow(ribs,6.)*1.36;
  if(id==20)c=vec3(.44,.8,1.)*(line+.74*pow(ribs,12.));
  if(id==23)c=vec3(.42,.64,.98)*(.2+abs(sin(16.*v+4.*sin(u*5.+s))))*tex(st);
  if(id==25||id==40){
   vec2 w=warp(unit(angle)+vec2(v*.26,s*.07),s*.61);
   float fire=pow(.5+.5*sin(7.*w.x+3.*v),3.);
   c=(id==25?vec3(1.8,.24,.02):vec3(.21,1.43,.04))*(fire+.6*line)+fire*fire*.32;
  }
  if(id==29)c=c.bgr*vec3(.33,1.05,1.75)+vec3(.11,.23,.62)*line;
  if(id==31)c=c.gbr+neon(angle+3.*v)*.37;
  if(id==43){
   vec2 dots=fract(vec2(u*48./TAU,depth*8.-s*6.))-.5;
   c=neon(2.*angle+t)*(.14*line+2.*exp(-35.*dot(dots,dots)));
  }
  c*=smoothstep(.04,.31,radius)*(.81+.46*b);
  flow=.42*p;
 }else{
  surface=false;
  if(id==4)flow=p*(.37+.31*b)+vec2(-p.y,p.x)*.51;
  if(id==42)flow=p*.97+.27*unit(t*.75);
  if(id==2)flow=vec2(.48,.23*sin(12.*p.x+s));
  if(id==3||id==26)flow+=.53*vec2(-p.y,p.x)*sin(8.*r+s);
  if(id==0||id==36)decay=2.25;
  if(id==22){decay=1.4;flow=1.15*p+.83*vec2(-p.y,p.x);}
  if(id==15){decay=1.95;flow=.87*p+.13*sin(12.*p.yx+t);}
 }
 vec2 src=uv-.5*dt*flow/scale;
 float border=min(min(src.x,src.y),min(1.-src.x,1.-src.y));
 vec3 old=texture2D(prev,src).rgb*smoothstep(0.,.015,border);
 float memory=exp(-dt*decay)*(1.-audio.w);
 gl_FragColor=vec4(old*memory+c*(surface?1.-memory:0.),1.);
}
