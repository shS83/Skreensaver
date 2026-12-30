// Use R and G from texture1 to look up X and Y in texture 2
uniform sampler2D tex;
uniform sampler2D colormap;

void main() {
  vec2 tc = gl_TexCoord[0].st;
  vec2 lookup = texture2D(tex, gl_TexCoord[0].st).xy;
  vec4 color  = texture2D(colormap, lookup * 0.98 + 0.01);
  gl_FragColor = color * gl_Color;
}

