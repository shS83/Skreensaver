// Texture*Color, but set alpha to the texture's color.
uniform sampler2D tex;

void main() {
  vec4 color;
  color.rgb = texture2D(tex, gl_TexCoord[0].st).rgb;
  color.a = (color.r + color.g + color.b) / 3.0;
  gl_FragColor = color * gl_Color;
}

