#version 120
uniform sampler2D previous;
uniform vec4 frame,audio;
varying vec2 uv;
void main(){
 vec2 scale=vec2(frame.x,1.);
 vec2 p=(uv-.5)*scale;
 float t=frame.y;
 vec2 wind=vec2(sin(9.*p.y+t)+.5*sin(17.*p.y-t),
                cos(8.*p.x-.81*t)+.4*cos(19.*p.x+t));
 vec2 vel=(.23+.46*audio.x)*p+(.38*sin(5.*length(p)-t)+.24*audio.y)*vec2(-p.y,p.x)
          +(.047+.04*audio.z)*wind;
 vec2 q=uv-frame.w*vel/scale;
 vec2 border=min(q,1.-q);
 float decay=exp(-frame.w*(6.4+3.*audio.x));
 gl_FragColor=vec4(texture2D(previous,q).rgb*decay*smoothstep(0.,.008,min(border.x,border.y)),1.);
}
