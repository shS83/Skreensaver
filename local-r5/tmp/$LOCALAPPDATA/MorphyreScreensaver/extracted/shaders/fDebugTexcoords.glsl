uniform sampler2D tex;
// debug texture coordinates by writing them out as rgb

void main() {
  vec4 color = texture2D(tex, gl_TexCoord[0].st);
  gl_FragColor.rg = gl_TexCoord[0].st;
  gl_FragColor.b = 0.0;
  gl_FragColor.a = 1.0;
}

