uniform sampler2D texa;
uniform sampler2D texb;
varying float yPosition;

void main() {
  if ((int(yPosition) & 1) == 1) 
    gl_FragColor = texture2D(texa, gl_TexCoord[0].st);
  else
    gl_FragColor = texture2D(texb, gl_TexCoord[0].st);
}

