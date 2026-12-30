#version 120
uniform float hdrOutput;
uniform vec4 sphere[19];
uniform vec4 view; // drawable size, seconds, bass envelope
uniform float theme,flight;
vec3 violet,blue;
const vec3 lightDir=vec3(-0.48,0.8,0.36);

vec3 sky(vec3 d){
 float y=abs(d.y);
 vec3 hue=mix(blue,violet,.5+.5*sin(3.0*d.x+2.0*d.z));
 vec3 c=vec3(.003,.004,.014)+hue*(.15*exp(-y*15.)+.55*exp(-y*105.));
 if(d.y>.012){
  vec2 grid=d.xz/(1.+d.y)*240.;
  float seed=fract(sin(dot(floor(grid),vec2(17.37,83.17)))*3254.2);
  float star=max(0.,(seed-.978)*45.);
  vec2 offset=fract(grid)-.5;
  c+=mix(hue,vec3(1),.7)*star*star*exp(-42.*dot(offset,offset));
 }
 // Long studio lights in the environment.
 vec2 q=d.xz/max(y,.001);
 float strip=abs(abs(q.x)-.72);
 c+=mix(hue,vec3(1),.76)*4.*(1.-smoothstep(.07,.1,strip))*(1.-smoothstep(.92,1.,abs(q.y)));
 c+=hue*1.6*exp(-12.*abs(length(q)-2.5));
 c+=vec3(5.)*pow(max(0.,dot(d,lightDir)),180.);
 return c;
}

// Nearest positive analytic intersection. Rays begin outside each ball.
int traceScene(vec3 o,vec3 d,out float t){
 t=d.y<-.00001?-o.y/d.y:1000.;
 int id=t<100.?-1:-2;
 for(int i=0;i<19;i++){
  vec3 v=sphere[i].xyz-o;
  float b=dot(v,d);
  float h=b*b-dot(v,v)+sphere[i].w*sphere[i].w;
  if(h>0.){
   float u=b-sqrt(h);
   if(u>.0005&&u<t){t=u;id=i;}
  }
 }
 return id;
}
float visibility(vec3 p,int self){
 float vis=1.;
 for(int i=0;i<19;i++){
  if(i==self)continue;
  vec3 v=sphere[i].xyz-p;
  float along=dot(v,lightDir);
  if(along>0.){
   float gap=sqrt(max(0.,dot(v,v)-along*along))-sphere[i].w;
   vis=min(vis,smoothstep(-.075,.075,gap/(along+.01)));
  }
 }
 return vis;
}
vec3 radiance(vec3 o,vec3 d){
 vec3 result=vec3(0),weight=vec3(1);
 for(int bounce=0;bounce<4;bounce++){
  float t;
  int id=traceScene(o,d,t);
  if(id==-2){result+=weight*sky(d);break;}
  vec3 p=o+t*d;
  vec3 n=vec3(0,1,0);
  if(id>=0)n=normalize(p-sphere[id].xyz);
  float rim=pow(clamp(1.+dot(n,d),0.,1.),5.);
  float direct=max(0.,dot(n,lightDir));
  if(direct>0.)direct*=visibility(p+n*.002,id);
  vec3 refl=reflect(d,n);
  if(id<0){
   float r=length(p.xz);
   float fade=exp(-.009*r*r);
   vec2 uv=p.xz*.65;
   float tile=mod(floor(uv.x)+floor(uv.y),2.);
   float ring=abs(r-6.15);
   vec3 tint=mix(violet,blue,.5+.5*sin(p.z*.6+view.z*.45));
   vec3 floorLight=vec3(.044,.045,.089)*(.22+direct)*(.28+tile)*fade;
   floorLight+=tint*(.08+.32*view.w)*smoothstep(.486,.50,max(abs(fract(uv.x)-.5),abs(fract(uv.y)-.5)))*fade;
   floorLight+=tint*(.22*exp(-ring*4.)+2.6*exp(-ring*50.))*(.55+view.w);
   result+=weight*floorLight;
   weight*=.32+.54*rim;
  }else{
   vec3 metal=id==0?mix(violet,blue,.25):mod(float(id),3.)<1.?vec3(.72,.85,.98):mod(float(id),3.)<2.?blue:violet;
   vec3 shell=mix(metal,vec3(1.),.08+.56*rim);
   float spec=pow(max(0.,dot(refl,lightDir)),100.);
   result+=weight*(metal*(.042+.32*direct)+vec3(3.2)*spec*direct+rim*metal*(.25+.75*view.w));
   weight*=shell*.91;
  }
  d=refl;o=p+n*.002;
  if(bounce==3)result+=weight*sky(d);
 }
 return result;
}
void main(){
 violet=vec3(.93,.035,.61);blue=vec3(.035,.48,1.);
 if(theme>.5){violet=vec3(.06,.97,.56);blue=vec3(.20,.13,1.);}
 if(theme>1.5){violet=vec3(1.,.11,.034);blue=vec3(1.,.68,.14);}
 // Cross the outer ring from above, then descend into the clear
 // corridor between the two orbits. No camera cuts at cycle boundaries.
 float a=flight*.44+.21*sin(flight*.74);
 float cycle=.5+.5*cos(flight*.69);
 float high=smoothstep(.04,.98,.5-.5*cos(flight*.345));
 float climb=high*cycle*cycle;
 float radius=mix(3.82+6.6*cycle*cycle,1.05,climb);
 float lift=smoothstep(.0,.32,cycle);
 float height=mix(1.42+.45*sin(flight*1.25),4.95+.68*sin(flight*.9),lift)+8.7*climb;
 vec3 eye=vec3(radius*cos(a),height,radius*sin(a));
 vec3 aim=vec3(-sin(a),0,cos(a))*(.8+1.4*cycle)*(1.-climb);
 aim.y=1.65+.24*sin(flight*.87);
 vec3 forward=normalize(aim-eye);
 vec3 right=normalize(cross(forward,vec3(0,1,0)));
 vec3 up=cross(right,forward);
 vec2 uv=(gl_FragCoord.xy-.5*view.xy)/min(view.y,view.x*.68);
 vec3 col=radiance(eye,normalize(mix(.84,1.30,cycle)*forward+uv.x*right+uv.y*up));
 col*=1.24/(1.+.42*dot(uv,uv));
 if(hdrOutput>.5){gl_FragColor=vec4(max(col,0.),1.);return;}
 col=col*(2.51*col+.03)/(col*(2.43*col+.59)+.14);
 gl_FragColor=vec4(pow(clamp(col,0.,1.),vec3(.4545)),1.);
}
