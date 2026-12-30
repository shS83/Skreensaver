uniform sampler2D tex;
uniform sampler2D bump;

varying vec3 eye_dir;

void main() {
  vec3 eyenorm = normalize(eye_dir);
  vec3 bumpvec = texture2D(bump, gl_TexCoord[0].st).xyz;
  vec2 offset;
  offset.x = length (cross(eyenorm, gl_TexCoord[1].xyz));
  offset.y = length (cross(eyenorm, gl_TexCoord[2].xyz));

  vec3 bumpdir = normalize(vec3((bumpvec.x-0.5)*2.0,
                                (bumpvec.y-0.5)*2.0,
                                 bumpvec.z));

  float height = bumpvec.b * 0.05 - 0.025;
  float light = dot(eyenorm, bumpdir);
  float specular = light*light;

  offset = offset * height;

  vec4 color = texture2D(tex, gl_TexCoord[0].st - offset);
  color.rgb = color.rgb * (0.5 + light*0.5) + specular*0.25;
  /*color.rg = offset*8 + 0.5;
  color.b = 0;*/
  /*color.rgb = eye_dir + 0.5;*/
  gl_FragColor = color * gl_Color;
}

