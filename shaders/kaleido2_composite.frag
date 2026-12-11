#version 330
uniform sampler2D trail;
uniform vec2 resolution;
uniform float sector_half,rotation,elapsed,bass,treble;
in vec2 uv;
out vec4 frag;
void main(){
    vec2 p=(uv-.5)*resolution/(.5*length(resolution));
    float r=length(p);
    float angle=atan(p.x,p.y)+rotation;
    float a=sector_half-abs(mod(angle+sector_half,2.0*sector_half)-sector_half);
    vec2 source=.5+.5*r*vec2(sin(a),cos(a));
    vec3 rays=texture(trail,source).rgb;
    float wave=.5+.5*sin(r*18.0+sin(a*16.0+elapsed*.21)*2.1-elapsed*.37);
    vec3 background=vec3(.007,.003,.016)+wave*vec3(.012,.002,.025);
    float center=exp(-r*r*1800.0)*(.15+.40*bass);
    vec3 rgb=background+rays*(1.15+.15*treble)+center*vec3(1,.36,.04);
    frag=vec4(1.0-exp(-rgb*1.35),1.0);
}
