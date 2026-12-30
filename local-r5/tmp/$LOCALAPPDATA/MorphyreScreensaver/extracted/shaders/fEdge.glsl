uniform sampler2D tex;

void main() {
  vec2 diff = vec2(1.0/256.0, 1.0/256.0);
  float amt =
    length(texture2D(tex, gl_TexCoord[0].st + vec2(diff.x, 0)).rgb -
           texture2D(tex, gl_TexCoord[0].st - vec2(diff.x, 0)).rgb) +
    length(texture2D(tex, gl_TexCoord[0].st + vec2(0, diff.y)).rgb -
           texture2D(tex, gl_TexCoord[0].st - vec2(0, diff.y)).rgb);
  gl_FragColor = gl_Color * 4.0 * amt;
  gl_FragColor.a = 1.0;
}

