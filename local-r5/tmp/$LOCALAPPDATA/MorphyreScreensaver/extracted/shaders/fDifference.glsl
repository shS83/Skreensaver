// subtract T[1] from T[0] (leave alpha as that from a)
// MUST SET offset and multiplier
// for starters, set offset=0, multiplier=1
uniform sampler2D tex1;
uniform sampler2D tex2;
uniform float offset;
uniform float multiplier;

void main() {
  vec3 a = texture2D(tex1, gl_TexCoord[0].st).rgb;
  vec3 b = texture2D(tex2, gl_TexCoord[0].st).rgb;

  gl_FragColor.rgb = vec3(abs(a.r-b.r)+offset, abs(a.g-b.g)+offset, abs(a.b-b.b)+offset)*gl_Color.rgb*multiplier;
  gl_FragColor.a = gl_Color.a;
}
