#version 120
uniform vec4 frame, audio;
varying vec3 surface;
void main(){
 float a=6.28318530718*gl_Vertex.x;
 float z=.32*exp(4.32*gl_Vertex.y);
 float t=frame.y, s=z+frame.z;
 float bend=.31*sin(s*.67+t*.22)+.12*sin(1.6*s);
 float r=1.0+.14*sin(3.*a+.9*s)+.09*cos(5.*a-.54*s+t)
         +(.045+.085*audio.x)*cos(3.*s+2.*a);
 vec2 center=vec2(bend,.32*cos(.53*s-.21*t))+
             z*.11*vec2(sin(t*.44),cos(t*.37));
 vec2 p=center+r*vec2(cos(a),sin(a));
 gl_Position=vec4(1.55*p/vec2(frame.x,1.),z-.2,z);
 surface=vec3(a,s,z);
}
