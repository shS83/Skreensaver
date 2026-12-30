//attribute vec4 gl_Color;

void main() {
  /* Create a normal environment map in the texture coordinates */
  vec3 normal = normalize( gl_NormalMatrix * gl_Normal );
  gl_TexCoord[0].x = 0.5 + normal.x*0.5;
  gl_TexCoord[0].y = 0.5 - normal.y*0.5;
  gl_TexCoord[1].xyz = gl_Normal.xyz;

  gl_FrontColor = gl_Color;
  gl_Position = ftransform();
}
