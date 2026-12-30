/* Flow tex by the DIFFERENCE in flowmap - so tex will flow 'down' the values.
 * color.A is the amount of time passed */

uniform sampler2D tex;

void main() {
  // Work out delta in texture
  float h  = texture2D(tex, gl_TexCoord[0].st).r;
  h = max(1 - abs(h-0.75)*10, 0);
  gl_FragColor.rgb = vec3(h,h,h);
  gl_FragColor.a = 1.0;
}

