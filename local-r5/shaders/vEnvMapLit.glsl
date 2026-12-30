void main() {

  vec3 trans_normal = gl_NormalMatrix*gl_Normal;
  float light = 0.6 + dot(trans_normal, vec3(0.4, 0.4, 0.4));

  gl_FrontColor.rgb = gl_Color.rgb * light;
  gl_FrontColor.a = gl_Color.a;

  gl_Position = ftransform();
  gl_TexCoord[0].st = normalize(trans_normal).xy*0.5 + 0.5;
}
