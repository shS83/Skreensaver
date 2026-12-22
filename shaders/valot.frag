#version 330 core
// Port of shS's Elavat valot shader. Audio is supplied by Skreensaver.
out vec4 fragColor;
uniform vec2 O,S;uniform float T,M;uniform vec4 V,A; // A = basso, keskiaanet, diskantti, isku
float h(vec2 p){return fract(sin(dot(p,vec2(127.1,311.7)))*43758.5453);}
float n(vec2 p){vec2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);
return mix(mix(h(i),h(i+vec2(1,0)),f.x),mix(h(i+vec2(0,1)),h(i+1.),f.x),f.y);}
float fbm(vec2 p){float a=.5,s=0.;for(int i=0;i<4;i++){s+=a*n(p);p=mat2(1.6,1.2,-1.2,1.6)*p;a*=.5;}return s;}
mat2 rot(float a){return mat2(cos(a),sin(a),-sin(a),cos(a));}
vec3 pal(float x){return .62+.38*cos(6.283*(x+vec3(0.,.33,.67)));}
float sq(float x){return x*x;}
float g(vec2 p,vec2 s){p/=s;return exp(-dot(p,p));}
vec3 dust(vec2 p,float sc,vec2 v,float dens){
 vec2 q=p*sc+v*T,c=floor(q),f=fract(q)-.5;float r=h(c);
 vec2 o=vec2(h(c+3.),h(c+7.))-.5;o*=.6;
 o+=.12*vec2(sin(T*(.5+r)+r*9.),cos(T*(.7+r)+r*5.));
 float d=length(f-o),tw=.5+.5*sin(T*(1.+3.*r)+r*40.);
 return step(r,dens)*((1.-smoothstep(.02,.09,d))+.25*exp(-d*9.))*tw*pal(h(c+11.)*.8)*(1.+2.5*A.z);}

vec3 egg(vec2 p){
 vec2 c=vec2(.03*sin(T*.31),.04*sin(T*.23));
 vec2 q=rot(.35*sin(T*.17)+V.x-.5)*(p-c);
 float a=atan(q.y,q.x),br=1.+.05*sin(T*.9)+.16*A.x;
 float wob=(fbm(vec2(cos(a),sin(a))*(1.5+2.*V.y)+T*.25)-.5)*(.12+.2*V.z+.25*A.y);
 float re=length(q/vec2(.30+.05*sin(T*.4),.42))/br+wob;
 vec3 col=mix(vec3(.08,.09,.14),vec3(.2,.38,.7),exp(-re*re*.35));
 vec3 rim=pal(a/6.283*(1.+step(.5,h(vec2(2.))))+T*.06+V.x);
 vec2 wp=q*5.+vec2(fbm(q*4.+T*.2),fbm(q*4.-T*.17))*2.;
 vec3 body=mix(vec3(.35,.55,.9),vec3(.97,.72,.62),smoothstep(.35,.65,fbm(wp+V.y*7.)));
 body=mix(body,vec3(.95,.9,.9),smoothstep(.55,.75,fbm(wp*1.4-T*.3)));
 col=mix(col,body,(1.-smoothstep(.6,1.05,re)));
 col=mix(col,rim,exp(-sq((re-1.)/.17)));
 float ring=fract(T*.13);
 col+=rim*exp(-sq((re-1.-ring*1.2)/.04))*(1.-ring)*.5;
 vec2 s=rot(T*.12)*(p-c-vec2(0,.36));
 float k=1.+.35*sin(T*2.1)+.15*sin(T*5.3)+1.3*A.w;
 vec2 d=rot(.785)*s;
 float ray=g(s,vec2(.09*k,.002))+g(s,vec2(.002,.09*k))+.5*(g(d,vec2(.05,.0015))+g(d,vec2(.0015,.05)));
 col+=vec3(1,.85,.65)*(ray+g(s,vec2(.015))*1.3+g(s,vec2(.07))*.3*k);
 return col+dust(p,14.,vec2(.0,-.25),.35);}

vec3 eclipse(vec2 p){
 vec3 col=vec3(.074,.074,.085);
 for(int i=0;i<4;i++){float f=float(i);
  float y=(f-1.5)*.07+(.06+.17*A.y)*sin(p.x*(4.+f+3.*V.x)+T*(.5+.17*f)+f*2.)+(fbm(vec2(p.x*4.-T*.3,f*5.+T*.1))-.5)*.25;
  float d=p.y-y;
  col+=mix(vec3(.2,.35,.8),vec3(.55,.75,1.),f/3.)*(exp(-abs(d)*(14.+8.*f))*.45+exp(-d*d*9000.)*.3);
  col+=pal(V.y+f*.15+p.x)*exp(-sq((d-.035)*40.))*.12;}
 vec2 c=vec2(.27*sin(T*.21+V.z*6.),.12*sin(T*.34));
 vec2 q=p-c;float r=length(q),R=.12+.05*V.w+.07*A.x,a=atan(q.y,q.x);
 float fl=fbm(vec2(cos(a),sin(a))*4.+vec2(T*.5,-T*.3)+r*8.);
 col+=vec3(.65,.8,1.)*exp(-max(r-R,0.)*(20.-14.*fl))*.8;
 col=mix(col,vec3(.03,.035,.07),(1.-smoothstep(R-.004,R+.004,r)));
 col+=vec3(1,.95,.9)*g(q-R*vec2(cos(T*.7),sin(T*.7)),vec2(.025));
 return col+dust(p,18.,vec2(.2,.05),.3)+dust(p,8.,vec2(-.08,.02),.18);}

vec3 aurora(vec2 p){
 vec3 col=mix(vec3(.11,.17,.14),vec3(.03,.05,.11),smoothstep(-.3,.8,p.y));
 col+=dust(p,22.,vec2(0),.3)*.8;
 for(int i=0;i<3;i++){float f=float(i);
  float x=p.x+.15*sin(p.y*2.5+T*.3+f*2.)+(fbm(vec2(p.y*2.-T*.2,f))-.5)*.3;
  float base=-.05+f*.12+.09*sin(x*7.+T*.4+f);
  float u=p.y-base;
  float cur=smoothstep(-.03,.03,u)*exp(-u*(3.5-f*.5));
  float str=pow(n(vec2(x*(16.+10.*V.x)+f*9.,T*.6)),2.)+.2;
  col+=mix(pal(.35+.2*f+V.y*.6),pal(.7+V.z*.5),clamp(u*2.,0.,1.))*cur*str*(.35+A.y+.5*A.w);}
 col+=vec3(.45,.68,.82)*g(p-vec2(.15*sin(T*.19),-.08),vec2(.5,.1))*(.3+A.x+.6*fbm(p*6.-vec2(T*.25,0)));
 float k=fract(T*.14),id=floor(T*.14);
 vec2 m=rot(.5)*(p-vec2(.5-k*1.6+.2*h(vec2(id)),.8-k*.7));
 col+=vec3(1,.9,.8)*g(m-vec2(.07,0),vec2(.09,.0025))*sin(3.14*k);
 float h1=-.25+(.06+.17*A.y)*sin(p.x*5.+1.+V.w*6.)+.02*fbm(p*9.);
 col=mix(col,vec3(.27,.43,.26)*(1.+(h1-p.y)*-.9),(1.-smoothstep(-.006,.006,p.y-h1)));
 float h2=-.48+.14*sin(p.x*4.-2.+V.x*6.);
 float gr=.018*n(vec2(p.x*90.+2.5*sin(T*1.4+p.x*9.),3.));
 col=mix(col,vec3(.43,.62,.33)*clamp(1.+(p.y-h2)*1.3,.25,1.),(1.-smoothstep(-.005,.005,p.y-h2-gr)));
 vec3 fly=dust(p,11.,vec2(.1*sin(T*.1),-.12),.3);
 return col+fly*vec3(1,1,.4)*(1.-smoothstep(-.3,0.,p.y));}

vec3 prism(vec2 p){
 vec3 col=vec3(.09,.095,.11);
 col+=vec3(.28,.38,.5)*g(p-vec2(.05*sin(T*.2),.2),vec2(.55,.4))*(.4+fbm(p*3.+T*.08));
 col+=vec3(.3,.22,.55)*g(p-vec2(.2*sin(T*.27),-.35),vec2(.4,.3));
 for(int i=0;i<5;i++){float f=float(i),r=h(vec2(f,3.));
  float an=.35*sin(T*(.13+.05*f)+f*1.7)+(V.y-.5)*.9;
  vec2 q=rot(an)*(p-vec2(0,-.45+.22*f+.08*sin(T*.3+f*3.)));
  float fl=.6+.4*fbm(vec2(q.x*9.-T*(1.+r),f));
  vec3 c=mix(vec3(.95,.55,.28),vec3(.8,.88,1.),r);
  col+=c*g(q,vec2(.45,.012+.015*r+.025*A.x))*fl*(.4+1.3*A.z)+c*g(q,vec2(.5,.06))*.14;
  col+=pal(q.x*1.3+T*.1)*g(q-vec2(0,.035),vec2(.3,.012))*.3;
  float x=fract(T*(.11+.07*r)+r)*1.4-.7;
  col+=vec3(1,.93,.85)*(g(q-vec2(x,0),vec2(.022))+g(q-vec2(x,0),vec2(.11,.002)));}
 return col+dust(p,16.,vec2(-.15,-.1),.35);}

void main(){
 vec2 p=(gl_FragCoord.xy-O-.5*S)/S.x;
 vec3 c=M<.5?egg(p):M<1.5?eclipse(p):M<2.5?aurora(p):prism(p);
 c=max(c,vec3(0.))*(.9+.35*A.w);
 c=1.-exp(-c*c*1.3-c*.45);
 c+=(h(gl_FragCoord.xy+fract(T))-.5)*.09;
 fragColor=vec4(clamp(c,0.,1.),1.);}
