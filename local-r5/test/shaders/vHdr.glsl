void main() {
  gl_FrontColor = gl_Color;
  gl_TexCoord[0].xy = gl_MultiTexCoord0.xy - gl_Normal.xy;
  gl_TexCoord[1].xy = gl_MultiTexCoord0.xy + gl_Normal.xy;

  gl_Position = ftransform();
}
