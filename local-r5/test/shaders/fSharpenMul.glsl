// sharpen T[0] and multiply by itself
// step is the distance to sharpen over
// for starters, set offset=0, multiplier=1
uniform sampler2D texa;
uniform vec2 step;
uniform float offset;
uniform float multiplier;

void main() {
  vec3 a = texture2D(texa, gl_TexCoord[0].st).rgb;
  vec3 b =
    texture2D(texa, gl_TexCoord[0].st + vec2(-step.x, -step.y)).rgb +
    texture2D(texa, gl_TexCoord[0].st + vec2(0, -step.y)).rgb*2.0 +
    texture2D(texa, gl_TexCoord[0].st + vec2(step.x, -step.y)).rgb +
    texture2D(texa, gl_TexCoord[0].st + vec2(-step.x, 0)).rgb*2.0 +    
    texture2D(texa, gl_TexCoord[0].st + vec2(step.x, 0)).rgb*2.0 +
    texture2D(texa, gl_TexCoord[0].st + vec2(-step.x, step.y)).rgb +
    texture2D(texa, gl_TexCoord[0].st + vec2(0, step.y)).rgb*2.0 +
    texture2D(texa, gl_TexCoord[0].st + vec2(step.x, step.y)).rgb;

  gl_FragColor.rgb = gl_Color.rgb*((a-(b/12.0))*multiplier*a + offset);
  gl_FragColor.a = 1.0;
}
