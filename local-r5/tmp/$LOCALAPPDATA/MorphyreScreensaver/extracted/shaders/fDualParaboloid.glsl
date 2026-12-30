uniform sampler2D tex_dp;
uniform sampler2D tex_env;

void main() {
  vec3 dp = gl_TexCoord[1].xyz;
  dp.z = 1.0 / (1.0 + abs(dp.z));
  dp.x = dp.x * dp.z * 0.25 + 0.5 + sign(dp.z)*0.25;
  dp.y = dp.y * dp.z * 0.5 + 0.5;

  gl_FragColor = texture2D(tex_dp, dp.xy) +
                 texture2D(tex_env, gl_TexCoord[0].st);
  gl_FragColor.a = 1.0;
}

