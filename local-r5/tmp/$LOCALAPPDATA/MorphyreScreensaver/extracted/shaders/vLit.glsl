//attribute vec4 gl_Color;

void main() {

  vec3 trans_normal = normalize(gl_NormalMatrix*gl_Normal);
  float light = dot(trans_normal, vec3(0.8, 0.8, -0.8))*0.5;
  if (light<0.0) light=0.0;
  gl_FrontColor.rgb = gl_Color.rgb * (light+0.5);
  gl_FrontColor.a = gl_Color.a;
  gl_BackColor = gl_FrontColor;

  gl_TexCoord[0] = gl_TextureMatrix[0] * gl_MultiTexCoord0;
  gl_Position = ftransform();
}
