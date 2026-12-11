#version 330
in vec2 local_uv;
in vec3 color;
uniform float deposit;
out vec4 frag;
void main(){
    float r=length(local_uv);
    if(r>=1.0)discard;
    float halo=exp(-r*r*7.0)*(1.0-smoothstep(.72,1.0,r))*.48;
    vec2 p=local_uv;
    float d=abs(p.x)*1.3+abs(p.y)*.85;
    float core=1.0-smoothstep(.20,.36,d);
    float hot=1.0-smoothstep(.035,.14,d);
    float facet= p.x>0.0 ? .85 : 1.0;
    vec3 rgb=color*(halo+core*facet*.9)+vec3(hot*.62)*max(max(color.r,color.g),color.b);
    frag=vec4(rgb*deposit,1.0);
}
