#version 330 core
uniform vec3 hue;
uniform float scale;
uniform vec3 eye,rightV,upV,front,origin;
uniform float time,aspect,seed,height;
out vec2 local;
out vec3 power;
out float depth;
uint state;
float rnd(){
    state=1664525u*state+1013904223u;
    uint v=state;
    v^=v>>16; v*=0x7feb352du; v^=v>>15;
    return float(v)*2.3283064e-10;
}
vec3 project(vec3 p){
    vec3 v=p+origin-eye;
    return vec3(dot(v,rightV)/aspect,dot(v,upV),dot(v,front)*.56);
}
vec3 pos(vec3 v,float t,float drag){
    return scale*v*((1.-exp(-drag*t))/drag)-vec3(0.,1.65*t*t,0.);
}
void main(){
    state=uint(gl_InstanceID)+uint(seed*65536.);
    float a=6.283185*rnd(), y=2.*rnd()-1.;
    vec3 dir=vec3(cos(a)*sqrt(1.-y*y),y,sin(a)*sqrt(1.-y*y));
    float t=time-.16*rnd(), life=.24+3.1*pow(rnd(),3.);
    float speed=2.+16.*pow(rnd(),3.);
    vec3 v=dir*speed;
    float drag=1.35+rnd()*2.9;
    vec3 p=pos(v,t,drag), c=project(p), prev=project(pos(v,max(0.,t-.011),drag));
    if(t<0. || t>life || c.z<.03 || prev.z<.03){
        gl_Position=vec4(2.,2.,2.,1.); return;
    }
    depth=length(p+origin-eye);
    vec2 scale=vec2(aspect,1.);
    vec2 streak=(c.xy/c.z-prev.xy/prev.z)*scale;
    vec2 axis=normalize(streak+vec2(.000001,0.));
    float w=max(1.3/height,(.0005+.004*pow(rnd(),6.))/c.z);
    const vec2 quad[6]=vec2[](vec2(-1,-1),vec2(1,-1),vec2(1,1),vec2(-1,-1),vec2(1,1),vec2(-1,1));
    local=quad[gl_VertexID];
    vec2 offset=axis*local.x*(w+length(streak)*.5)+vec2(-axis.y,axis.x)*local.y*w;
    gl_Position=vec4(c.xy/c.z+(offset-streak*.5)/scale,0.,1.);
    float h=1.-t/life;
    power=1.8*(hue+.07)*h*h*(.055+6.*pow(rnd(),9.));
    power*=1.-smoothstep(.76,1.35,time);
}
