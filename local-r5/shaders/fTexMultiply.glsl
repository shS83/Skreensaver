// multiply T[0] by T[1]'s alpha channel
uniform sampler2D texa;
uniform sampler2D texb;

void main() {
  vec3 a = texture2D(texa, gl_TexCoord[0].st).rgb;
  float amt = texture2D(texb, gl_TexCoord[0].st).a;

  gl_FragColor.rgb = a*amt;
  gl_FragColor.a = 1.0;
}
