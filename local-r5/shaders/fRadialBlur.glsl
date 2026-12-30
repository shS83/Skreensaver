uniform sampler2D tex;
uniform float amount;

void main() {
  vec2 diff = (0.5 - gl_TexCoord[0].st) * amount;
  vec3 color =
    texture2D(tex, gl_TexCoord[0].st + diff*0.02).rgb +
    texture2D(tex, gl_TexCoord[0].st + diff*0.04).rgb +
    texture2D(tex, gl_TexCoord[0].st + diff*0.06).rgb +
    texture2D(tex, gl_TexCoord[0].st + diff*0.08).rgb +
    texture2D(tex, gl_TexCoord[0].st + diff*0.10).rgb +
    texture2D(tex, gl_TexCoord[0].st + diff*0.12).rgb +
    texture2D(tex, gl_TexCoord[0].st + diff*0.14).rgb +
    texture2D(tex, gl_TexCoord[0].st + diff*0.16).rgb;
  gl_FragColor.rgb = color.rgb * gl_Color.rgb * 0.125;
  gl_FragColor.a = gl_Color.a;
}

