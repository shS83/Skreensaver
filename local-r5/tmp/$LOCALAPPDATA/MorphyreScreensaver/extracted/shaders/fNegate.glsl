uniform sampler2D tex;

void main() {
  vec4 color = texture2D(tex, gl_TexCoord[0].st);
  gl_FragColor.rgb = gl_Color.a + color.rgb * (1.0 - gl_Color.a*2.0);
  gl_FragColor.a = color.a;
}

