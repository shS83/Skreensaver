#version 330 core
in vec3 pos,n;
in float material;
uniform vec3 eye,lights[24],colors[24];
uniform sampler3D field;
uniform float time;
out vec4 frag;
void main(){
    float dist=length(pos-eye);
    float m=texture(field,pos*.012).r;
    float grain=texture(field,pos*.11).r;
    vec3 albedo=mix(vec3(.045,.033,.12),vec3(.025,.15,.19),m*m);
    float rim=max(0.,dot(n,normalize(vec3(.34,.48,-.9))));
    vec3 c=albedo*(.14+rim*.88);
    if(material>0.){
        albedo=material<1.5?vec3(.04,.023,.04):vec3(.016,.095,.105);
        c=albedo*(.05+.6*rim+.055*material);
    }else{
        float h=pos.y*1.7+.12*sin(time+pos.x*.31);
        float line=abs(fract(h)-.5);
        float w=clamp(fwidth(h),.002,.16);
        c+=vec3(.08,.02,.17)*(1.-smoothstep(.005,.01+w,line))*(1.-smoothstep(20.,50.,dist));
    }
    for(int i=0;i<24;i++){
        vec3 l=lights[i]-pos;
        float d2=dot(l,l);
        if(d2<180.)c+=colors[i]*albedo*(.25+.75*max(dot(n,normalize(l)),0.))*max(0.,22./(1.7+d2)-.12);
    }
    c*=.53+.47*m+.32*grain;
    c=mix(c,vec3(.056,.026,.13),1.-exp(-dist*dist*.00019));
    frag=vec4(c,dist);
}
