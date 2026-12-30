#version 120
uniform int id;
uniform vec4 frame,audio;
uniform sampler2D art;
varying vec3 pos,color;
varying vec2 coord;
void main(){
 if(id==41){
  vec4 face=texture2D(art,vec2(coord.x,coord.y*.5+.5));
  gl_FragColor=vec4(face.rgb*face.a,face.a);
 }else if(id==2||id==3||id==4||id==19||id==26||id==39||id==42){
  float edge=1.-smoothstep(.0,1.,abs(coord.y));
  gl_FragColor=vec4(color*edge*2.,edge);
 }else{
  vec3 n=normalize(cross(dFdx(pos),dFdy(pos)));
  vec3 refl=texture2D(art,.5+.48*n.xy+.14*pos.xy).rgb;
  vec3 tint=.56+.54*cos(4.*pos.y+frame.z+vec3(0,2,4));
  if(id==0)tint=mix(vec3(.04,.18,1.5),vec3(1.6,.03,.24),smoothstep(-.75,.75,pos.x));
  if(id==22)tint=vec3(.68,.30,1.);
  if(id==37)tint=vec3(1.2,.33,.06);
  float l=.15+.7*abs(dot(n,normalize(vec3(.5,.8,.4))));
  vec3 c=tint*(l+.66*pow(1.-abs(n.z),2.))+.55*refl+pow(l,12.)*3.;
  if(id==15)c=(.15+refl*1.4)*l;
  gl_FragColor=vec4(c,1.);
 }
}
