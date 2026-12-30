uniform sampler2D tex;

void main() {
  vec2 diff = vec2(1.0/256.0, 1.0/256.0);
  vec4 color =
    texture2D(tex, gl_TexCoord[0].st + vec2(diff.x, 0)) +
    texture2D(tex, gl_TexCoord[0].st + vec2(0, diff.y)) +
    texture2D(tex, gl_TexCoord[0].st - vec2(diff.x, 0)) +
    texture2D(tex, gl_TexCoord[0].st - vec2(0, diff.y));
  gl_FragColor = color * gl_Color * 0.25;
}

