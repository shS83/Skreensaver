uniform sampler2D tex;
uniform sampler2D flowmap;

void main() {
  vec2 tc = gl_TexCoord[0].st;
  vec4 flow_val = texture2D(flowmap, tc);
  vec2 flow = flow_val.rg - 0.5;
  vec2 texcoord_a = tc + (flow * 0.05);

  vec4 color;
  color = texture2D(tex, texcoord_a);
  gl_FragColor = color;
}

