uniform sampler2D tex_orig;
uniform sampler2D tex_a;
uniform sampler2D tex_b;
uniform sampler2D tex_c;

void main() {
  vec3 mult = 2.0*gl_Color.rgb;
  vec3 color = (texture2D(tex_orig, gl_TexCoord[0].st).rgb*mult +
                texture2D(tex_a, gl_TexCoord[0].st).rgb +
                texture2D(tex_b, gl_TexCoord[0].st).rgb +
                texture2D(tex_c, gl_TexCoord[0].st).rgb);
  gl_FragColor.rgb = color;
  gl_FragColor.a = gl_Color.a;
}

