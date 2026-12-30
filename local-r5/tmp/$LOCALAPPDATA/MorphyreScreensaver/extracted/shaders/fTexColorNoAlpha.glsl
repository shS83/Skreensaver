// Texture*Color, but set alpha to the alpha of the color (not of the texture)
uniform sampler2D tex;

void main() {
  vec4 color;
  color.rgb = texture2D(tex, gl_TexCoord[0].st).rgb;
  color.a = 1.0;
  gl_FragColor = color * gl_Color;
}

