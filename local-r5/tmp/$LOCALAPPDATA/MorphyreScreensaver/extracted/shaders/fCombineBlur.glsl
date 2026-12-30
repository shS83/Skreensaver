// mix T[0] and T[1] by the amount specified in Alpha channel. 0=texa, 1=texb
// texa is blurred as well
// MESSED AROUND WITH ---> colorb*8
uniform sampler2D texa;
uniform sampler2D texb;
uniform vec2 step;

void main() {
  vec3 a =
    texture2D(texa, gl_TexCoord[0].st + vec2(-step.x, -step.y)).rgb +
    texture2D(texa, gl_TexCoord[0].st + vec2(0, -step.y)).rgb*2.0 +
    texture2D(texa, gl_TexCoord[0].st + vec2(step.x, -step.y)).rgb +
    texture2D(texa, gl_TexCoord[0].st + vec2(-step.x, 0)).rgb*2.0 +
    texture2D(texa, gl_TexCoord[0].st).rgb*4.0 +
    texture2D(texa, gl_TexCoord[0].st + vec2(step.x, 0)).rgb*2.0 +
    texture2D(texa, gl_TexCoord[0].st + vec2(-step.x, step.y)).rgb +
    texture2D(texa, gl_TexCoord[0].st + vec2(0, step.y)).rgb*2.0 +
    texture2D(texa, gl_TexCoord[0].st + vec2(step.x, step.y)).rgb;
  vec3 b = texture2D(texb, gl_TexCoord[0].st).rgb;

  gl_FragColor.rgb = (a*(1.0-gl_Color.a)/16.0 + b*gl_Color.a*6.0) * gl_Color.rgb;
  gl_FragColor.a = 1.0;
}
