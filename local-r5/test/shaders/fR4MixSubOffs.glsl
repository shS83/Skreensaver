// For R4 compat. mode, see R4.pur3h CR4Mix
uniform sampler2D texa;
uniform sampler2D texb;

void main() {
  vec4 a = texture2D(texa, gl_TexCoord[0].st).rgba;
  vec4 b = texture2D(texb, gl_TexCoord[0].st).rgba;

  gl_FragColor = a-b+0.5;
}
