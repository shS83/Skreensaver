varying vec3 eye_dir;

void main() {
  gl_FrontColor = gl_Color;
  gl_Position = ftransform();

  vec3 normal = gl_NormalMatrix * gl_Normal;
  gl_TexCoord[0].xy = gl_MultiTexCoord0.xy;
  gl_TexCoord[1].xyz = gl_NormalMatrix * gl_MultiTexCoord1.xyz;
  gl_TexCoord[2].xyz = gl_NormalMatrix * gl_MultiTexCoord2.xyz;

  vec4 world_pos = gl_ModelViewMatrix * gl_Vertex;
  vec3 ed = normalize(world_pos.xyz - vec3(0.0, 0.0, 0.0));

  eye_dir.x = dot(ed, gl_TexCoord[1].xyz);
  eye_dir.y = dot(ed, gl_TexCoord[2].xyz);
  eye_dir.z = dot(ed, normal);
}
