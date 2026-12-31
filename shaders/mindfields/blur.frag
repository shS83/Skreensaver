#version 330 core
uniform sampler2D source,sparks;
uniform vec3 axis;
in vec2 uv;
out vec4 frag;
void main(){
    vec3 sum=vec3(0.);
    float weight=0.;
    for(int i=-6;i<=6;i++){
        float w=exp(-.075*float(i*i));
        vec2 u=uv+axis.xy*float(i);
        vec3 c=texture(source,u).rgb;
        if(axis.z>0.)c+=max(texture(sparks,u).rgb-.25,vec3(0.))*(1.-texture(source,u).a);
        sum+=c*w;
        weight+=w;
    }
    frag=vec4(sum/weight,1.);
}
