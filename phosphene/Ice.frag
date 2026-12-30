#version 120
// Ice Cubefield: one moving depth layer per pass, in linear HDR.
uniform vec4 frame,audio,plane;
uniform sampler2D prev,art;
varying vec2 uv;
const float eta=1.309;
mat2 turn(float a){float c=cos(a),s=sin(a);return mat2(c,s,-s,c);}
vec3 random3(vec2 key){
 return texture2D(art,(mod(key,256.)+.5)/256.).rgb;
}
vec3 sky(vec3 d){
 float horizon=exp(-6.*abs(d.y+.18));
 return vec3(.003,.011,.029)+vec3(.017,.062,.105)*horizon+
        vec3(.043,.103,.155)*pow(max(0.,dot(d,normalize(vec3(-.65,.96,1.)))),4.);
}
vec3 studio(vec3 d){
 float soft=pow(max(0.,dot(d,normalize(vec3(-.6,.95,-.32)))),8.);
 float band=1.-smoothstep(.035,.075,abs(d.x+.45*d.z-.24));
 float rim=1.-smoothstep(.008,.025,abs(d.y+.24*d.x+.41));
 float top=smoothstep(.72,.79,d.y)*(1.-smoothstep(.3,.42,abs(d.x)));
 return sky(d)+vec3(.24,.57,.84)*soft+vec3(.9,1.,1.)*
   (top*3.1+band*smoothstep(-.2,.1,d.y)*2.1+rim*1.95)*(1.+audio.z*.65);
}
// Uneven faces with a shallow hollow on each side and a rounded bevel.
float ice(vec3 p){
 vec3 d=abs(p)-vec3(.728,.693,.708);
 float bowl=max(0.,.97-dot(p,p));
 return length(max(d,0.))+min(0.,max(d.x,max(d.y,d.z)))-.268+
        .26*bowl*bowl+.012*sin(6.*p.x+3.*p.z)*cos(5.*p.y-2.*p.x);
}
vec3 normalAt(vec3 p,vec2 offset){
 vec2 e=vec2(.002,0.);
 vec3 n=vec3(ice(p+e.xyy)-ice(p-e.xyy),ice(p+e.yxy)-ice(p-e.yxy),
             ice(p+e.yyx)-ice(p-e.yyx));
 vec2 st=p.xy+vec2(.61,-.87)*p.z+offset;
 vec3 rip=texture2D(art,st*.023).xyz-.5;
 rip+=.24*(texture2D(art,st*.091).xyz-.5);
 return normalize(normalize(n)+.043*rip);
}
float fresnel(float c){return .018+.982*pow(clamp(1.-c,0.,1.),5.);}
vec3 outside(vec3 ray,vec2 st){
 if(plane.z>.5)return sky(ray);
 float edge=max(abs(st.x-.5),abs(st.y-.5));
 return mix(texture2D(prev,clamp(st,0.,1.)).rgb,sky(ray),smoothstep(.46,.51,edge));
}
void main(){
 float z=plane.y,tm=frame.y;
 vec2 scale=vec2(frame.x,1.);
 vec2 screen=(2.*uv-1.)*scale;
 vec3 ray=normalize(vec3(screen,1.74));
 vec3 behind=plane.z>.5?sky(ray):texture2D(prev,uv).rgb;
 gl_FragColor=vec4(behind,1.);
 if(z<1.38)return;
 float spin=.076*tm+.89*plane.x;
 mat2 roll=turn(spin);
 vec2 shift=vec2(.49*sin(.42*tm+plane.x*3.1)-.37,.35*cos(tm*.37+plane.x*1.8));
 shift+=vec2(1.34,.64)*mod(plane.x,2.);
 vec2 pos=roll*(ray.xy*z/ray.z)-shift;
 vec2 cell=floor(pos/5.15+.5);
 vec3 seed=random3(cell+plane.x*vec2(17.,31.)+vec2(13.,6.));
 vec2 center=turn(-spin)*(5.15*cell+shift+.56*(seed.xy-.5));
 float size=.79+.23*seed.z+.045*audio.x;
 vec3 origin=vec3(center,z);
 float along=dot(origin,ray);
 if(length(origin-along*ray)>1.54*size)return;
 // World-to-local rotation, with independent slow tumbling.
 mat3 R=mat3(1.);
 for(int i=0;i<3;i++){
  vec3 v=R[i];
  v.xz=turn(.39+seed.x*2.7+frame.z*.24)*v.xz;
  v.yz=turn(.35+seed.y*3.4+tm*.22)*v.yz;
  v.xy=turn(seed.z*4.1-.13*tm)*v.xy;
  R[i]=v;
 }
 vec3 dir=R*ray;
 vec3 p=R*((along-1.56*size)*ray-origin)/size;
 float dist=0.;
 for(int i=0;i<17;i++){
  dist=ice(p);
  if(dist<.001||dist>3.)break;
  p+=dir*dist*.91;
 }
 if(dist>.004)return;
 vec2 offset=seed.xy*17.;
 vec3 n=normalAt(p,offset);
 vec3 ref=reflect(dir,n)*R;
 float f=fresnel(-dot(dir,n));
 vec3 color=studio(ref)*f;
 vec3 energy=vec3(1.-f);
 vec3 inside=refract(dir,n,1./eta);
 vec3 entry=p;
 // Exit refraction and up to two total internal reflections.
 for(int bounce=0;bounce<3;bounce++){
  p+=inside*.026;
  float path=.026;
  for(int j=0;j<14;j++){
   float stepLen=-ice(p);
   if(stepLen<.001)break;
   path+=stepLen;
   p+=stepLen*inside;
  }
  vec3 normal=normalAt(p,offset);
  vec3 outDir=refract(inside,-normal,eta);
  vec3 attenuation=exp(-path*vec3(.29,.102,.069));
  color+=energy*(1.-attenuation)*vec3(.12,.43,.70);
  energy*=attenuation;
  if(dot(outDir,outDir)>.1){
   vec3 w=outDir*R;
   vec3 hit=origin+size*(p*R);
   vec2 st=.5+.87*(hit.xy+3.6*w.xy/max(w.z,.12))/((z+3.6)*scale);
   vec3 transmitted=w.z>.15?outside(w,st):studio(w);
   float face=fresnel(dot(outDir,normal));
   color+=energy*(1.-face)*(transmitted+.135*studio(w));
   energy*=face;
   if(face<.07)break;
  }
  inside=reflect(inside,normal);
 }
 color+=energy*.47*studio(inside*R);
 // A cloudy core and tiny air inclusions fixed to the ice, not the camera.
 vec2 q=entry.xy+entry.z*vec2(-.73,.62)+offset;
 vec3 noise=texture2D(art,q*.019).rgb;
 float frost=texture2D(art,q*.043).g*.37+noise.x*.63;
 float cloud=smoothstep(.43,.92,frost)*exp(-2.2*dot(cross(entry,dir),cross(entry,dir)));
 color+=vec3(.32,.59,.79)*cloud;
 vec2 grid=q*23.;
 vec3 air=random3(floor(grid));
 float bubble=length(fract(grid)-.2-.6*air.xy);
 float ring=1.-smoothstep(.015,.056,abs(bubble-.106*air.z));
 color+=vec3(.68,.92,1.)*ring*smoothstep(.89,.99,air.z)*(.1+cloud);
 color+=vec3(.37,.69,.84)*smoothstep(.81,.985,texture2D(art,q*.48).r)*(.14+cloud);
 float fade=smoothstep(1.38,2.4,z)*(1.-smoothstep(18.,21.6,z));
 gl_FragColor=vec4(mix(behind,color,fade),1.);
}
