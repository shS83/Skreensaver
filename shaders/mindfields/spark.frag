#version 330 core
in vec2 local;
in vec3 power;
in float depth;
uniform sampler2D fire;
uniform vec3 viewport;
out vec4 frag;
void main(){
    float z=texture(fire,gl_FragCoord.xy/viewport.xy).a;
    if(depth>z+.05) discard;
    frag=vec4(power*max(0.,1.-local.y*local.y)*smoothstep(0.,.35,1.-abs(local.x)),0.);
}
