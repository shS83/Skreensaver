#version 120
varying vec2 uv;
void main(){gl_Position=gl_Vertex;uv=gl_Vertex.xy*.5+.5;}
