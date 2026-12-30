#version 120
varying vec2 uv;
uniform sampler2D source;
uniform vec2 direction;
void main(){vec3 c=texture2D(source,uv).rgb*.227027; c+=(texture2D(source,uv+direction*1.384615).rgb+texture2D(source,uv-direction*1.384615).rgb)*.316216;c+=(texture2D(source,uv+direction*3.230769).rgb+texture2D(source,uv-direction*3.230769).rgb)*.070270;gl_FragColor=vec4(c,1.);}
