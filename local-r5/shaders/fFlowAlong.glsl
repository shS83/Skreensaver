/* Flow tex by the DIFFERENCE in flowmap - so tex will flow 'down' the values.
 * color.A is the amount of time passed */

uniform sampler2D tex;
uniform sampler2D flowmap;
uniform vec2 step;

void main() {
  // Work out delta in texture
  float h  = texture2D(flowmap, gl_TexCoord[0].st).r;
  float dx = h - texture2D(flowmap, vec2(gl_TexCoord[0].s+step.x, gl_TexCoord[0].t)).r;
  float dy = h - texture2D(flowmap, vec2(gl_TexCoord[0].s, gl_TexCoord[0].t+step.y)).r;
  // multiply by color a
  dx = dx * gl_Color.a;
  dy = dy * gl_Color.a;
  // now use color r and g to describe what dir things should go in
  float mx = (gl_Color.r-0.5)*2.0;
  float my = (gl_Color.g-0.5)*2.0;
  float px = dx*mx - dy*my;
  float py = dy*mx + dx*my;
  // lookup using the delta
  vec4 color;
  color = texture2D(tex, vec2(gl_TexCoord[0].s+px, gl_TexCoord[0].t+py));
  gl_FragColor = color*0.8;
}

