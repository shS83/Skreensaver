// mix T[0] and T[1] by the amount specified in Alpha channel. 0=texa, 1=texb
uniform sampler2D texa;
uniform sampler2D texb;

void main() {
  vec3 a = texture2D(texa, gl_TexCoord[0].st).rgb;
  vec3 b = texture2D(texb, gl_TexCoord[0].st).rgb;

  gl_FragColor.rgb = (a*(1.0-gl_Color.a) + b*gl_Color.a) * gl_Color.rgb;
  gl_FragColor.a = 1.0;
}
