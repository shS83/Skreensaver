// mix T[0] and T[1] by the amount specified in T[2]
uniform sampler2D tex1;
uniform sampler2D tex2;
uniform sampler2D tex3;

void main() {
  vec3 a = texture2D(tex1, gl_TexCoord[0].st).rgb;
  vec3 b = texture2D(tex2, gl_TexCoord[0].st).rgb;
  vec3 mix = texture2D(tex3, gl_TexCoord[0].st).rgb;

  gl_FragColor.rgb = a*(1.0 - mix.rgb) + b*mix.rgb;
  gl_FragColor.a = gl_Color.a;
}
