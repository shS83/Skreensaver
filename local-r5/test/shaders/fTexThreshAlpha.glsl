uniform sampler2D tex;
uniform float thresh;
// Texture, but threshold the alpha...

void main() {
  vec4 color = texture2D(tex, gl_TexCoord[0].st);
  gl_FragColor.rgb = color.rgb * gl_Color.rgb;
  if (color.a > thresh)
    gl_FragColor.a = gl_Color.a;
  else
    gl_FragColor.a = 0.0;
}

