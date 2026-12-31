#version 330 core
in vec2 uv;
out vec4 frag;
uniform vec3 eye,rightV,upV,front,origin;
uniform float time,aspect,seed;
uniform int steps;
uniform sampler2D scene;
uniform float scale;
uniform sampler3D field;
float noise3(vec3 p){ return textureLod(field,p/128.,0.).r*2.-1.; }
float cloud(vec3 p){
    const mat3 rot=mat3(.00,.80,.60,-.80,.36,-.48,-.60,-.48,.64);
    float v=0., a=.56;
    for(int i=0;i<5;i++){
        v+=a*noise3(p);
        p=rot*p*2.08+13.2;
        a*=.53;
    }
    return v;
}
float hash(vec2 p){return fract(52.982*fract(dot(p,vec2(.06711056,.00583715))));}
void main(){
    vec2 st=(uv*2.-1.)*vec2(aspect,1.);
    vec3 ray=normalize(front+.56*(rightV*st.x+upV*st.y));
    float t=time;
    frag=vec4(0.);
    if(t>=5.95) return;
    float rise=1.-exp(-.51*t);
    float h=3.95*rise+.025*t;
    float grow=1.-exp(-4.2*t);
    float cap=.045+1.50*grow+1.23*rise;
    float roll=smoothstep(.22,2.1,t);
    float drift=smoothstep(3.35,6.06,t);
    float fade=1.-smoothstep(4.90,5.95,t);
    float spread=1.+.32*drift;
    vec3 o=(eye-origin)/scale;
    // Clip each ray to the entire plume, including the stationary base.
    vec3 extent=vec3(cap*1.43,0.,cap*1.43)*spread;
    vec3 inv=1./mix(ray,vec3(.000001),lessThan(abs(ray),vec3(.000001)));
    vec3 a=(vec3(0.,-1.6,0.)-extent-o)*inv;
    vec3 b=(vec3(0.,h+2.25+1.9*drift,0.)+extent-o)*inv;
    vec3 lo=min(a,b),hi=max(a,b);
    float start=max(0.,max(lo.x,max(lo.y,lo.z))),endD=min(hi.x,min(hi.y,hi.z));
    endD=min(endD,texture(scene,uv).a/scale);
    if(endD<=start)return;
    float ds=(endD-start)/float(steps);
    float d=start+hash(gl_FragCoord.xy)*ds;
    float T=1.,depth=500.;
    vec3 col=vec3(0.);
    vec3 shift=vec3(seed,0.,seed*.39);
    float thickness=mix(cap*.89,1.02,roll);
    for(int i=0;i<steps && T>.009;i++,d+=ds){
        vec3 p=o+d*ray;
        // Trace the late smoke backwards through a rising, diverging flow.
        float breakup=0.;
        if(drift>0.){
            vec3 cell=(p-vec3(.22,1.35,-.12)*drift)*1.12+shift;
            vec3 gust=vec3(noise3(cell),noise3(cell+21.),noise3(cell-19.));
            p.xz=(p.xz-drift*(1.04*gust.xz+vec2(.24,-.13)))/spread;
            p.y-=drift*(1.16+.84*gust.y);
            breakup=drift*(.84+.52*noise3(cell*1.8)+.56*gust.x+.23*gust.y);
        }
        float y=p.y-h;
        float r=length(p.xz);
        vec2 dir=p.xz/max(r,.0001);
        float u=clamp(p.y/max(.01,h),0.,1.);
        float width=grow*(.39+.32*pow(1.-u,4.)+.64*u*u*u+.035*t);
        float stem=min(width-r,min(p.y+.06,-y))-.95*(1.-grow);
        float base=(.98-length(vec2(r/(.01+1.52*grow),p.y/.31)))*.41-.72*(1.-grow);
        float dome=(1.-length(vec2(r/cap,(y-.25*roll)/thickness)))*thickness;
        vec2 v=vec2(r-.69*cap,y+.15*roll);
        float ring=.31*cap-length(v);
        // Plumes spilling past the rim form a thinner secondary curl.
        vec2 lip=v-vec2(.17*cap,-.15);
        float phase=1.65*t-1.6*length(lip);
        vec2 curl=vec2(cos(phase)*lip.x-sin(phase)*lip.y,sin(phase)*lip.x+cos(phase)*lip.y);
        float rim=.22-abs(length(lip)-.52)+.12*noise3(vec3(dir*3.,seed)+vec3(curl,0.)*4.);
        ring=max(ring,rim-.08-1.2*(1.-roll));
        float head=max(dome,ring-1.4*(1.-roll));
        float body=max(stem,base);
        if(max(head,body)<-.55)continue;

        // Backtrace the toroidal flow. Material rises inside, spills over
        // the crown, descends outside and curls inward underneath.
        float rad=length(v);
        float turn=1.45*max(t-.43,0.) + roll*1.35*exp(-1.6*rad*rad);
        float sn=sin(turn),cs=cos(turn);
        vec2 back=mat2(cs,sn,-sn,cs)*v;
        vec3 adv=vec3(dir.x,0.,dir.y)*(.69*cap+back.x)+vec3(0.,back.y,0.);
        vec3 q=adv*mix(2.65/cap,2.1,roll);
        float neck=smoothstep(-.32,.32,body-head);
        vec3 jet=vec3(p.x,p.y-1.62*t,p.z)*2.5;
        if(base>stem)jet=vec3(p.x,p.y-.17*t,p.z)*2.8;
        q+=shift; jet+=shift;
        float n=noise3(q);
        vec3 warp=vec3(n,noise3(q+31.),noise3(q-24.));
        float f=cloud(q*1.78+warp*.72+vec3(0.,-.18*t,0.));
        vec3 detail=vec3(p.x,y,p.z)*3.1+shift;
        detail.y+=.58*t*smoothstep(.55,.88,r/cap);
        float eddy=noise3(detail+warp*.45);
        float grain=noise3(detail*2.2);
        float rough=.33*n+.45*f+roll*(.24*eddy+.105*grain);
        if(neck>.001){
            float j=noise3(jet);
            rough=mix(rough,.21*j+.24*noise3(jet*2.1+j)+.08*grain,neck);
            n=mix(n,j,neck);
        }
        float shell=max(head,body)+rough*min(1.,cap)+.09*max(0.,1.-abs(head-body)*3.);
        float rho=smoothstep(-.09,.15,shell-breakup)*fade*(1.-.86*drift)*smoothstep(-.36,.015,p.y);
        if(rho<.001)continue;
        float heat=1.16-.48*length(vec2(r/cap,y/thickness))+.62*f+.34*n-.43*t+.12*shell;
        heat+=roll*.33*exp(-abs(y+.38)*1.8);
        float ember=smoothstep(.22,.62,heat);
        vec3 flame=vec3(1.,.04,.002)+vec3(.55,.48,.035)*smoothstep(.41,.78,heat)
                   +vec3(.4,.96,.78)*smoothstep(.73,1.08,heat);
        float shadow=noise3(q+vec3(-.34,.5,.18));
        shadow-=roll*.62*(eddy-noise3(detail+warp*.45+vec3(-.29,.48,.12)));
        float light=clamp(.47+.25*y-.16*p.x+.38*(n-shadow)-.27*f,0.,1.);
        light=mix(light,clamp(.35-.33*p.x+.32*(n-shadow)-.16*f,0.,1.),neck);
        vec3 smoke=mix(vec3(.012,.012,.016),vec3(.22,.21,.205),light*light);
        smoke+=vec3(.33,.06,.006)*exp(-2.*abs(shell))*max(0.,1.-t*.52);
        vec3 src=smoke+flame*ember*(.14+8.*pow(max(heat,0.),4.));
        src+=vec3(19.,15.,11.)*exp(-t*19.);
        float alpha=1.-exp(-rho*ds*7.);
        col+=T*alpha*src;
        T*=1.-alpha;
        if(T<.47 && depth>499.) depth=d;
    }
    frag=vec4(col,1.-T);
}
