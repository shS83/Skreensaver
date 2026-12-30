uniform sampler2D tex;
uniform sampler2D flowmap;

void main() {
  vec2 tc = gl_TexCoord[0].st;
  vec4 flow_val = texture2D(flowmap, tc);
  vec2 flow = flow_val.rg - 0.5;
  vec2 texcoord_a = tc + (flow * 0.05);
  vec2 texcoord_b = tc + (flow * 0.1);

  vec4 color;
  color.r = texture2D(tex, texcoord_a).r;
  color.g = texture2D(tex, texcoord_b).g;
  color.rg = color.rg - (flow_val.bb + 0.005);
  color.rg = max(color.rg, vec2(0,0));
  color.b = 0.0;
  color.a = gl_Color.a;
  gl_FragColor = color;
}

