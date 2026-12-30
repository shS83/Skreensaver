// Texture*Color, but set alpha to the alpha of the color (not of the texture)
// and also slightly desaturates (by 1/2)
uniform sampler2D tex;

void main() {
  vec4 color;
  color.rgb = texture2D(tex, gl_TexCoord[0].st).rgb;
  float light = (color.r+color.g+color.b) * 0.1666;
  color.a = 1.0;
  gl_FragColor = (color * 0.5 + light) * gl_Color;
}

