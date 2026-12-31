#version 330 core
uniform vec3 eye,rightV,upV,front,origin;
uniform float time,aspect,seed,height,scale;
out vec2 local;
out vec3 power;
out float depth;
float h(float x){return fract(sin(x*13.583+seed)*4317.49);}
vec3 curve(int i,float u){
    float k=float(i);
    float a=6.2831853*u;
    if(i==0){
        float r=.25+6.6*(time-.16);
        return vec3(r*cos(a),1.75+.28*sin(a)*r,r*sin(a));
    }
    float parent=mod(k-1.,9.)+1.;
    float phase=parent*2.39996+seed;
    float clock=floor(26.*time+parent);
    float v=i>9?.51+u*.36:u;
    float bend=i>9?.72*u:0.;
    float angle=phase+v*1.32+.14*h(clock+parent)+bend;
    float r=2.+h(parent)*1.62+.42*sin(v*8.+phase);
    vec3 p=vec3(r*cos(angle),2.85+1.48*sin(phase+v*3.1)+bend,r*sin(angle));
    float id=floor(v*32.+.5)+parent*127.+clock*43.;
    return p+vec3(h(id)-.5,h(id+13.)-.5,h(id+31.)-.5)*.31;
}
vec3 view(vec3 p){
    vec3 v=origin+p*scale-eye;
    return vec3(dot(v,rightV)/aspect,dot(v,upV),.56*dot(v,front));
}
void main(){
    int i=gl_InstanceID/64,j=gl_InstanceID%64;
    float k=float(i);
    float amp=i==0?smoothstep(.16,.27,time)*(1.-smoothstep(.67,1.17,time)):
        smoothstep(.29,.62,time)*(1.-smoothstep(.87,1.52,time))*
        smoothstep(.36,.82,h(mod(k-1.,9.)+floor(time*21.)*37.));
    // After the first pulse split the filaments into independent short sparks.
    if(i>0){
        float group=floor(float(j)/8.);
        float phase=floor(time*26.+fract(k*.39));
        float gap=mod(float(j),8.);
        float part=step(gap,3.+floor(3.*h(group+phase+k*32.)))*
                   smoothstep(.18,.72,h(phase*17.+group*5.+k));
        amp*=mix(1.,part,smoothstep(.35,.68,time));
    }
    if(amp<.01){gl_Position=vec4(2.,2.,2.,1.);return;}
    vec3 A=curve(i,float(j)/64.),B=curve(i,float(j+1)/64.);
    vec3 a=view(A),b=view(B);
    if(min(a.z,b.z)<.04){gl_Position=vec4(2.,2.,2.,1.);return;}
    vec2 s=vec2(aspect,1.),d=(b.xy/b.z-a.xy/a.z)*s;
    vec2 axis=normalize(d+vec2(.0000001,0.));
    const vec2 quad[6]=vec2[](vec2(-1,-1),vec2(1,-1),vec2(1,1),vec2(-1,-1),vec2(1,1),vec2(-1,1));
    local=quad[gl_VertexID];
    float w=max(1.58/height,.013*scale/a.z)*(i==0?1.75:i>9?.72:1.);
    vec2 offset=axis*local.x*(w+length(d)*.5)+vec2(-axis.y,axis.x)*local.y*w;
    gl_Position=vec4(a.xy/a.z+(offset+d*.5)/s,0.,1.);
    depth=length(origin+mix(A,B,.5+.5*local.x)*scale-eye);
    power=vec3(.38,1.45,4.7)*amp*(i>9?.54:1.);
}
