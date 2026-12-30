#version 120
uniform vec4 frame, audio;
varying vec3 surface;
void main(){
 float a=surface.x,s=surface.y,z=surface.z,t=frame.y;
 float u=a+.34*s+.34*sin(.68*s-2.*a+.37*t)+.18*sin(3.*a+.81*s);
 float v=3.*u+.44*sin(5.*u-1.42*s)+.27*sin(2.*s+t);
 float d=sin(v);
 float width=.11+.07*audio.y+.06*cos(3.*s-2.*a);
 float silk=exp(-abs(d)*3.8);
 float edge=exp(-abs(d-width)*45.);
 float hair=pow(.5+.5*cos(107.*d+5.*s),9.);
 float shine=pow(.5+.5*sin(5.*a+2.6*s+.6*t),5.);
 float hue=.5+.5*sin(u+1.5*sin(t*.4)+.34*s);
 vec3 col=mix(vec3(.048,.014,.85),vec3(.02,1.14,1.34),smoothstep(.36,.88,hue));
 col=mix(col,vec3(1.24,.014,.36),smoothstep(.62,1.,1.-hue));
 float fold=.5+.5*cos(7.*u-s);
 vec3 light=col*(silk*(.15+.34*fold+hair*(.31+.65*audio.z))
          +edge*(1.7+1.25*audio.x)+shine*.12);
 light+=vec3(.76,.64,.92)*shine*edge*(2.+audio.z);
 float depth=smoothstep(.35,1.15,z)*(1.-smoothstep(8.,22.,z));
 float gain=mix(1.-exp(-frame.w*9.),1.,audio.w);
 gl_FragColor=vec4(light*depth*gain,0.);
}
