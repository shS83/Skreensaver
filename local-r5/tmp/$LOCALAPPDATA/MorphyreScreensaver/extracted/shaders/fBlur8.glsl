// mix T[0] is blurred as well
// step is the amount to blur by...
uniform sampler2D texa;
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

  gl_FragColor.rgb = gl_Color.rgb*a/16.0;
  gl_FragColor.a = 1.0;
}
