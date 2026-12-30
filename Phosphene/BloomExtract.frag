#version 120
varying vec2 uv;
uniform sampler2D source;
uniform vec2 stepSize;
uniform float threshold;
void main(){vec3 c=vec3(0.);for(int x=0;x<2;x++)for(int y=0;y<2;y++)c+=texture2D(source,uv+(vec2(float(x),float(y))-.5)*stepSize).rgb*.25;
float b=max(c.r,max(c.g,c.b));float knee=.5;float soft=clamp(b-threshold+knee,0.,2.*knee);soft=soft*soft/(4.*knee);float weight=threshold>0.?max(b-threshold,soft)/max(b,.0001):1.;gl_FragColor=vec4(max(c,0.)*clamp(weight,0.,1.),1.);}
