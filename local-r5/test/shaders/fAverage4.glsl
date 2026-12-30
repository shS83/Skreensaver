// Average all 4 textures together
uniform sampler2D texa;
uniform sampler2D texb;
uniform sampler2D texc;
uniform sampler2D texd;

void main() {
  vec4 a = texture2D(texa, gl_TexCoord[0].st);
  vec4 b = texture2D(texb, gl_TexCoord[0].st);
  vec4 c = texture2D(texc, gl_TexCoord[0].st);
  vec4 d = texture2D(texd, gl_TexCoord[0].st);

  gl_FragColor = a*0.25 + b*0.25 + c*0.25 + d*0.25;
}
