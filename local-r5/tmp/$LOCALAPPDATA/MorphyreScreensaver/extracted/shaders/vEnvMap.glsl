void main() {
  gl_FrontColor = gl_Color;
  gl_Position = ftransform();

  vec3 u = normalize( vec3(gl_ModelViewMatrix * gl_Vertex) );
  vec3 n = normalize( gl_NormalMatrix * gl_Normal );
  vec3 r = reflect( u, n );
  float m = 2.0 * sqrt( r.x*r.x + r.y*r.y + (r.z+1.0)*(r.z+1.0) );

  gl_TexCoord[0].s = r.s/m + 0.5;
  gl_TexCoord[0].t = 0.5 - r.t/m;
}
