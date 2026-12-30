#version 120
uniform sampler2D light;
uniform bool hdr;
varying vec2 uv;
void main(){
 vec3 c=texture2D(light,uv).rgb;
 gl_FragColor=vec4(hdr?c:sqrt(c/(1.+c)),1.);
}
