uniform sampler2D tex;

void main() {
  vec2 lo = max(gl_TexCoord[0].st, vec2(0,0));
  vec2 hi = min(gl_TexCoord[1].st, vec2(1,1));

  vec3 color = (texture2D(tex, vec2(lo.s, lo.t)).rgb +
                texture2D(tex, vec2(hi.s, lo.t)).rgb +
                texture2D(tex, vec2(lo.s, hi.t)).rgb +
                texture2D(tex, vec2(hi.s, hi.t)).rgb) * 0.25;
  color = color - gl_Color.rgb;
  float light = (color.r + color.g + color.b) * 0.33;
  color.rgb = max(color + light, vec3(0.0, 0.0, 0.0));
  gl_FragColor.rgb = color;
  gl_FragColor.a = color;
}

