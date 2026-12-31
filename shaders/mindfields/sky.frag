#version 330 core
in vec2 uv;
uniform vec3 front,rightV,upV;
uniform float aspect;
uniform sampler2D sky;
out vec4 frag;
float hash(vec3 p){
    p=fract(p*.1031);p+=dot(p,p.yzx+33.33);return fract((p.x+p.y)*p.z);
}
void main(){
    vec2 st=(uv*2.-1.)*vec2(aspect,1.);
    vec3 r=normalize(front+.56*(rightV*st.x+upV*st.y));
    vec3 c=vec3(.001,.001,.005);
    vec3 axis=normalize(vec3(.59,.255,-1.)),east=normalize(cross(axis,vec3(0,1,0)));
    vec2 p=vec2(dot(r,east),-dot(r,cross(east,axis)))/max(.001,dot(axis,r));
    vec2 tex=vec2(.825,.331)+p*vec2(.39,.6933);
    if(dot(axis,r)>0.&&length(p)<.59){
        vec3 skyCol=texture(sky,tex).rgb;
        c+=pow(skyCol,vec3(2.2))*(1.-smoothstep(.29,.39,length(p)));
    }
    vec3 s=310.*r;
    float star=smoothstep(.978,1.,hash(floor(s)))*exp(-25.*dot(fract(s)-.5,fract(s)-.5));
    c+=star*vec3(.52,.67,1.)*smoothstep(.121,.126,length(p)+step(dot(axis,r),0.));
    c+=vec3(.072,.029,.16)*exp(-max(0.,r.y)*6.8);
    frag=vec4(c,500.);
}
