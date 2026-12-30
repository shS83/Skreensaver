#version 120
varying vec2 uv;
uniform sampler2D scene,bloom0,bloom1,bloom2;
uniform float strength,exposure;
void main(){vec3 c=max(texture2D(scene,uv).rgb,0.);vec3 b=texture2D(bloom0,uv).rgb*.5+texture2D(bloom1,uv).rgb*.3+texture2D(bloom2,uv).rgb*.2;c=(c+b*strength)*exposure; c=clamp(c*(2.51*c+.03)/(c*(2.43*c+.59)+.14),0.,1.);gl_FragColor=vec4(c,1.);}
