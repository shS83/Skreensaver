// Use brightness from texture1 to look up Y in texture 2 (X=0.5)
uniform sampler2D tex;
uniform sampler2D colormap;

void main() {
  vec2 tc = gl_TexCoord[0].st;
  vec3 col = texture2D(tex, gl_TexCoord[0].st).rgb;
  float bright = (col.r+col.g+col.b)/3.0;
  vec4 color  = texture2D(colormap, vec2(0.5, bright));
  gl_FragColor = color * gl_Color;
}

