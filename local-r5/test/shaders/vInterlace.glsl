varying float yPosition;

void main() {
  gl_FrontColor = gl_Color;
  gl_TexCoord[0] = gl_TextureMatrix[0] * gl_MultiTexCoord0;

  gl_Position = ftransform();
  yPosition = gl_Vertex.y;
}
