// testure a mono texture - use the interpolation to help smooth the whiteness
uniform sampler2D tex;

void main() {
  vec4 color = texture2D(tex, gl_TexCoord[0].st);
  float v = (color.r > 0.5) ? 1.0 : 0.0;
  gl_FragColor = vec4(v,v,v,color.a) * gl_Color;
}

