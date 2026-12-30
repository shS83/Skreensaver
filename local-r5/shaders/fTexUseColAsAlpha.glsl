// Use T[0]'s colour with T[1]'s color as alpha
uniform sampler2D texa;
uniform sampler2D texb;

void main() {
  gl_FragColor.rgb = texture2D(texa, gl_TexCoord[0].st).rgb;
  vec3 color = texture2D(texb, gl_TexCoord[0].st).rgb;
  gl_FragColor.a = (color.r + color.g + color.b) / 3.0;  
}
