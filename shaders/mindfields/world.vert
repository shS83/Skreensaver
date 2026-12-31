#version 330 core
layout(location=0) in vec3 point;
layout(location=1) in vec3 normal;
layout(location=2) in float kind;
uniform vec3 eye,front,rightV,upV;
uniform float aspect;
out vec3 pos,n;
out float material;
void main(){
    pos=point;n=normal;material=kind;
    vec3 v=point-eye;
    float z=dot(v,front);
    gl_Position=vec4(dot(v,rightV)/(.56*aspect),dot(v,upV)/.56,1.0005*z-.1,z);
}
