uniform sampler2D tex;
uniform sampler2D warp;
uniform vec2 blur;
/* Warps 'tex' by the texture 'warp' - R and G map directly to X and Y with no
 * offset */

void main() {
  vec4 warp_val = texture2D(warp, gl_TexCoord[0].st);

  vec3 color = texture2D(tex, vec2(warp_val.r, warp_val.g)).rgb/**2.0*/ +
               texture2D(tex, vec2(warp_val.r-blur.x, warp_val.g)).rgb +
               texture2D(tex, vec2(warp_val.r+blur.x, warp_val.g)).rgb +
               texture2D(tex, vec2(warp_val.r, warp_val.g-blur.y)).rgb +
               texture2D(tex, vec2(warp_val.r, warp_val.g+blur.y)).rgb;
  gl_FragColor.rgb = color * 0.2 * gl_Color.rgb;
  gl_FragColor.a = gl_Color.a;
}

