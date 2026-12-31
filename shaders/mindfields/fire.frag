#version 330 core
in vec2 uv;
out vec4 frag;
uniform vec3 eye,rightV,upV,front,origin;
uniform float time,aspect,seed;
uniform int steps,shape;
uniform sampler2D scene;
uniform vec3 hue;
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
float hash(vec2 p){uvec2 u=uvec2(p);uint h=u.x*0x9E3779B9u+u.y*0x85ebca6bu;h^=h>>16;h*=0x7feb352du;h^=h>>15;return float(h)*2.3283064e-10;}
void main(){
    vec2 st=(uv*2.-1.)*vec2(aspect,1.);
    vec3 ray=normalize(front+0.56*(rightV*st.x+upV*st.y));
    float t=time;
    frag=vec4(0.);
    // Smoke starts at 1.35 s. The EMP disperses in half the time.
    float air=max(0.,t-1.35)*(shape==2?2.:1.);
    float cool=smoothstep(.57,1.35,t);
    if(air>=2.8) return;
    float rise=1.-exp(-.51*t);
    float h=3.95*rise+.025*t;
    if(shape==0)h+=.8*smoothstep(.55,1.9,t);
    if(shape!=0)h=2.6*(1.-exp(-1.9*t))+.22*t;
    float grow=1.-exp(-4.2*t);
    float cap=.045+1.50*grow+1.23*rise;
    float roll=smoothstep(.22,2.1,t);
    float drift=smoothstep(0.,2.8,air);
    float fade=pow(1.-smoothstep(.85,2.8,air),2.);
    float spread=1.+.32*drift;
    vec3 o=(eye-origin)/scale;
    // Clip each ray to the entire plume, including the stationary base.
    vec3 extent=vec3(cap*1.43,0.,cap*1.43)*spread;
    if(shape!=0)extent.xz=vec2(shape==3?6.6:5.1);
    vec3 inv=1./mix(ray,vec3(.000001),lessThan(abs(ray),vec3(.000001)));
    vec3 a=(vec3(0.,-1.6,0.)-extent-o)*inv;
    vec3 b=(vec3(0.,h+(shape==0?2.25:4.7)+1.9*drift,0.)+extent-o)*inv;
    vec3 lo=min(a,b),hi=max(a,b);
    float start=max(0.,max(lo.x,max(lo.y,lo.z))),endD=min(hi.x,min(hi.y,hi.z));
    endD=min(endD,texture(scene,uv).a/scale);
    if(endD<=start)return;
    float ds=(endD-start)/float(steps);
    float d=start+hash(gl_FragCoord.xy)*ds;
    float T=1.;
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
        if(shape!=0){
            vec3 local=p-vec3(0.,h,0.);
            float R=length(local);
            vec3 axis=local/max(R,.001);
            float radius=.035+2.23*grow+.34*rise;
            vec3 q=local*1.72+shift-vec3(0.,.48*t,0.);
            float shell=radius-R;
            float accent=0.;
            if(shape==2){
                // 6 axial + 8 diagonal + 12 edge + 24 intermediate spikes.
                float angle=.48*t+seed;
                axis.xz=mat2(cos(angle),sin(angle),-sin(angle),cos(angle))*axis.xz;
                vec3 u=abs(axis);
                float hi=max(max(u.x,u.y),u.z),lo=min(min(u.x,u.y),u.z);
                float mid=u.x+u.y+u.z-hi-lo;
                float tips=max(max(hi,(hi+mid+lo)*.57735027),
                               max((hi+mid)*.70710678,(hi+.41421356*mid)*.92387953));
                float side=R*sqrt(max(0.,1.-tips*tips));
                float spike=(radius*1.58-R*tips)*.235-side;
                shell=max(radius*.77-R,spike-.45*cool);
                accent=smoothstep(.72,1.1,R/radius);
            }else if(shape==3){
                // Each burst keeps its own silhouette, handedness and staggered jets.
                float key=floor(seed*8192.);
                float broad=hash(vec2(key,2.));
                float head=radius*(.68+.26*broad)-length(local*vec3(.93,1.+.65*broad,1.));
                float stem=min((.31+.46*broad+.14*cos(p.y*2.7+seed))*grow-length(p.xz),min(p.y,-y));
                shell=max(head,stem);
                int jets=3+min(5,int(6.*hash(vec2(key,3.))));
                for(int j=0;j<jets;j++){
                    float k=float(j)*19.;
                    vec4 v=vec4(hash(vec2(key,k+4.)),hash(vec2(key,k+5.)),
                                hash(vec2(key,k+6.)),hash(vec2(key,k+7.)));
                    float age=max(0.,t-v.w*.34);
                    if(age<=0.)continue;
                    float a=seed+6.283185*(float(j)+.83*v.x)/float(jets);
                    float lift=-.55+1.93*v.y;
                    vec3 dir=normalize(vec3(cos(a),lift,sin(a)));
                    float reach=(2.65+2.55*v.z)*(1.-exp(-(1.6+2.9*v.x)*age));
                    float along=clamp(dot(local,dir),0.,reach);
                    float u=along/max(.01,reach);
                    vec3 side=vec3(-sin(a),0.,cos(a)),normal=cross(dir,side);
                    float spin=(v.w>.5?-1.:1.)*(1.12+2.45*v.z);
                    float twist=4.+7.*v.w;
                    float bend=.38+1.04*v.y;
                    float phase=twist*u+spin*age+a;
                    vec3 offset=bend*u*u*(side*sin(phase)+normal*cos(phase));
                    float width=.18+.32*hash(vec2(key,k+8.));
                    float trail=(width+.13*u)*grow-length(local-dir*along-offset);
                    float endPhase=twist+spin*age+a;
                    vec3 tip=bend*(side*sin(endPhase)+normal*cos(endPhase));
                    float puff=(width+.19+.29*v.y)*grow-length(local-dir*reach-tip);
                    shell=max(shell,max(trail,puff));
                }
            }else{
                // Soft lobes flowing around a green core.
                shell=radius*.77-R;
                for(int j=0;j<7;j++){
                    float k=float(j),a=k*2.39996+seed+.57*t;
                    float v=(k-3.)*.28;
                    vec3 dir=vec3(cos(a)*sqrt(1.-v*v),v,sin(a)*sqrt(1.-v*v));
                    float lobe=radius*(.37+.09*sin(t*4.+k))-length(local-dir*radius*(.67+.12*sin(3.*t+a)));
                    float m=max(0.,.48-abs(shell-lobe));
                    shell=max(shell,lobe)+m*m/1.92;
                }
            }
            if(shell<-.56 || p.y<-.15)continue;
            float f=cloud(q+noise3(q*.71));
            shell+=mix(shape==2?.115:shape==3?.48:.24,.64,cool)*f-breakup*1.46;
            float rho=smoothstep(-.075,.13,shell)*fade*(1.-.94*drift);
            float heat=exp(-1.22*t);
            float rim=exp(-3.2*abs(shell));
            float power=(.05+3.45*heat+rim*.56)*max(.12,1.+1.72*f);
            vec3 src=hue*power+pow(hue,vec3(.35))*max(0.,f+.15)*heat*.8+vec3(.28,.42,.55)*heat*heat;
            if(shape==3)src*=vec3(.85,.16,1.);
            if(shape==1){
                float pockets=smoothstep(.32,.51,noise3(q*.64+13.)*.63+f);
                vec3 lava=mix(vec3(1.,.027,.001),vec3(1.7,.84,.12),smoothstep(.33,.63,f+.09));
                src=mix(vec3(.004,.71,.023)*power,lava*power,pockets);
                src+=vec3(.055,.36,.025)*rim;
            }
            if(shape==2){
                src*=vec3(.11,.40,1.);
                src+=vec3(.14,.46,1.)*accent*(.4+1.4*heat);
                src+=vec3(.035,.31,1.)*pow(max(0.,1.-abs(dot(axis,ray))),4.)*rim;
            }
            float gray=clamp(.092+.078*axis.y-.05*axis.x+.13*f+.04*noise3(q+3.),.012,.29);
            src=mix(src,vec3(gray),cool);
            float alpha=1.-exp(-rho*ds*mix(shape==1?1.9:3.4,1.75,cool));
            col+=T*alpha*src;T*=1.-alpha;continue;
        }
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
        src=mix(src,vec3(mix(.014,.22,light*light)),cool);
        float alpha=1.-exp(-rho*ds*mix(7.,2.4,cool));
        col+=T*alpha*src;
        T*=1.-alpha;
    }
    frag=vec4(col,1.-T);
}
