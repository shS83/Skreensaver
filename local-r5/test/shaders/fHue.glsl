uniform sampler2D tex;
uniform vec4 hsb;

void main() {  
  vec3 tc = texture2D(tex, gl_TexCoord[0].st).rgb;
  
  gl_FragColor.r = tc.r * hsb.r + tc.g * hsb.g + tc.b * hsb.b + hsb.a;
  gl_FragColor.g = tc.r * hsb.b + tc.g * hsb.r + tc.b * hsb.g + hsb.a;
  gl_FragColor.b = tc.r * hsb.g + tc.g * hsb.b + tc.b * hsb.r + hsb.a;
  gl_FragColor.a = gl_Color.a;
}

