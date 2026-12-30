uniform sampler2D tex;
uniform sampler2D warp;
/* Warps 'tex' by the texture 'warp' - R and G map directly to X and Y with no
 * offset */

void main() {
  vec4 warp_val = texture2D(warp, gl_TexCoord[0].st);

  vec3 color = texture2D(tex, warp_val.rg).rgb;
  gl_FragColor.rgb = color * gl_Color.rgb;
  gl_FragColor.a = gl_Color.a;
}

