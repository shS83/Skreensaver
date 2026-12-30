varying vec4 eye_pos;
varying vec4 pixel_pos;

void main() {
  eye_pos = gl_ModelViewMatrixInverse * vec4(0.0,0.0,0,1);
  pixel_pos = gl_Vertex;

  gl_Position = gl_ModelViewProjectionMatrix * gl_Vertex;
}
