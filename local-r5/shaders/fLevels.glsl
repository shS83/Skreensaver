// front = offset + blur(T[1])-offset * multiplier
// MUST SET offset and multiplier
// for starters, set offset=0.5, multiplier=1, step=1/128.0
uniform sampler2D tex;
uniform float offset;
uniform float multiplier;
uniform vec2 step;

void main() {
  vec3 a =
    (texture2D(tex, gl_TexCoord[0].st).rgb +
     texture2D(tex, gl_TexCoord[0].st + vec2(step.x, 0)).rgb +
     texture2D(tex, gl_TexCoord[0].st + vec2(0, step.y)).rgb +
     texture2D(tex, gl_TexCoord[0].st - vec2(step.x, 0)).rgb +
     texture2D(tex, gl_TexCoord[0].st - vec2(0, step.y)).rgb) * 0.2;

  gl_FragColor.rgb = (offset + (a-offset)*multiplier) * gl_Color.rgb;
  gl_FragColor.a = gl_Color.a;
}
