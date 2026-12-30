// ((T[1] - T[0]) - offset)*multiplier , then make greyscale(leave alpha as that from a)
// MUST SET offset and multiplier
// for starters, set offset=0, multiplier=1
uniform sampler2D tex1;
uniform sampler2D tex2;
uniform float offset;
uniform float multiplier;

void main() {
  vec3 a = texture2D(tex1, gl_TexCoord[0].st).rgb;
  vec3 b = texture2D(tex2, gl_TexCoord[0].st).rgb;
  float diff = (abs(a.r-b.r)+abs(a.g-b.g)+abs(a.b-b.b))/3.0 + offset;

  gl_FragColor.rgb = gl_Color.rgb*(multiplier*diff);
  gl_FragColor.a = gl_Color.a;
}
