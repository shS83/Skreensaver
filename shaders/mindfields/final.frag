#version 330 core
uniform sampler2D scene,fire,glow;
uniform vec3 flash,novaPos,eye,front,rightV,upV;
uniform int flashEnabled;
uniform float white,novaAge,aspect;
in vec2 uv;
out vec4 frag;
void main(){
    vec2 u=uv;
    vec3 halo=vec3(0.);
    vec3 v=novaPos-eye;
    float z=dot(v,front);
    if(novaAge<2. && z>.01){
        vec2 s=vec2(aspect,1.);
        vec2 p=(uv-.5)*s-vec2(dot(v,rightV),dot(v,upV))/(1.12*z);
        float r=length(p);
        float wave=(r-27.*novaAge/(1.12*z))*37.;
        float ring=exp(-wave*wave-4.*novaAge);
        u-=.012*ring*normalize(p+vec2(.00001))/s;
        halo=vec3(.16,.105,.06)*ring;
        if(flashEnabled!=0)halo+=vec3(5.,3.,1.)*exp(-r*4.-novaAge*20.);
    }
    vec4 f=texture(fire,u);
    vec3 c=texture(scene,u).rgb*(1.-f.a)+f.rgb+.39*texture(glow,u).rgb+halo;
    c*=.89-.45*dot(uv-.5,uv-.5);
    c=clamp((c*(2.51*c+.03))/(c*(2.43*c+.59)+.14),0.,1.);
    vec3 rgb=pow(c,vec3(1./2.2));
    rgb+=min(flash,vec3(.14))*(1.-rgb)*(1.-f.a);
    frag=vec4(mix(rgb,vec3(1.),white),1.);
}
