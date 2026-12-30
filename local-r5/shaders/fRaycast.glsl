uniform sampler3D volume;
uniform sampler2D envmap;
varying vec4 eye_pos;
varying vec4 pixel_pos;

const float PIXEL_STEP = 1.0 / 32.0;

vec3 get_color(vec3 dir) {
  vec3 dp;
  dp.z = 1.0 / (1.0 + abs(dir.z));
  dp.x = dir.x * dp.z * 0.25 + 0.5 + sign(dp.z)*0.25;
  dp.y = dir.y * dp.z * 0.5 + 0.5;
  return texture2D(envmap, dp.xy).rgb;
}

vec3 get_normal(vec4 voxel, vec3 pos) {
  vec3 normal;
  normal.x = texture3D(volume, pos.xyz + vec3(PIXEL_STEP,0,0)).r - voxel.r;
  normal.y = texture3D(volume, pos.xyz + vec3(0,PIXEL_STEP,0)).r - voxel.r;
  normal.z = texture3D(volume, pos.xyz + vec3(0,0,PIXEL_STEP)).r - voxel.r;
  return normalize(normal);
}

void main() {
  vec3 ray_dir = normalize(pixel_pos.xyz - eye_pos.xyz);
  vec3 ray_pos = normalize(eye_pos.xyz) + ray_dir*0.5  + 0.5;
  // TODO: calculate where ray hits the volume...

  vec4 voxel = texture3D(volume, ray_pos.xyz);

  // Step several times. The green channel gives us the minimum distance until
  // we hit something
  for(int i=0; i<=5;i++) {
    ray_pos = ray_pos + ray_dir*voxel.g;
    voxel = texture3D(volume, ray_pos.xyz);
  }

  vec3 color = vec3(0,0,0);

  vec3 offs = ray_pos-0.5;
  if (voxel.r > 0.01) {
      vec3 normal = get_normal(voxel, ray_pos);

      color = vec3(0,0,0.5);

      ray_dir = reflect(ray_dir, normal);
      // step us away a little just to get started
      ray_pos = ray_pos + ray_dir*PIXEL_STEP*2.0;

      /* iterate a little more */
      for(int i=0; i<=5;i++) {
        ray_pos = ray_pos + ray_dir*voxel.g;
        voxel = texture3D(volume, ray_pos.xyz);
      }

      if (voxel.r > 0.01) {
        color = color + vec3(0,0,0.5);
        normal = get_normal(voxel, ray_pos);
        ray_dir = reflect(ray_dir, normal);
      }
    }

  color = color + get_color(ray_dir);
  gl_FragColor.rgb = color;
  gl_FragColor.a = 1.0;
}

