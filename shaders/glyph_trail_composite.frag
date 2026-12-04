#version 330
uniform sampler2D u_trail;
uniform sampler2D u_current;
uniform vec2 u_resolution;
uniform vec2 u_source_resolution;
uniform float u_energy;
uniform float u_treble;
in vec2 uv;
out vec4 frag;

void main() {
    vec2 texel = 1.0 / max(u_source_resolution, vec2(1.0));
    vec3 core = texture(u_trail, uv).rgb;
    vec4 fresh = texture(u_current, vec2(uv.x, 1.0 - uv.y));
    vec3 halo = vec3(0.0);
    halo += texture(u_trail, uv + vec2( 2.0 * texel.x, 0.0)).rgb;
    halo += texture(u_trail, uv + vec2(-2.0 * texel.x, 0.0)).rgb;
    halo += texture(u_trail, uv + vec2(0.0,  2.0 * texel.y)).rgb;
    halo += texture(u_trail, uv + vec2(0.0, -2.0 * texel.y)).rgb;
    halo += texture(u_trail, uv + vec2( 1.5 * texel.x,  1.5 * texel.y)).rgb;
    halo += texture(u_trail, uv + vec2(-1.5 * texel.x, -1.5 * texel.y)).rgb;
    halo += texture(u_trail, uv + vec2( 1.5 * texel.x, -1.5 * texel.y)).rgb;
    halo += texture(u_trail, uv + vec2(-1.5 * texel.x,  1.5 * texel.y)).rgb;
    vec3 wideHalo = texture(u_trail, uv + vec2( 7.0 * texel.x, 0.0)).rgb
                  + texture(u_trail, uv + vec2(-7.0 * texel.x, 0.0)).rgb
                  + texture(u_trail, uv + vec2(0.0,  7.0 * texel.y)).rgb
                  + texture(u_trail, uv + vec2(0.0, -7.0 * texel.y)).rgb;

    vec2 centered = (uv - 0.5) * vec2(u_resolution.x / max(u_resolution.y, 1.0), 1.0);
    float vignette = 1.0 - 0.34 * smoothstep(0.30, 1.15, length(centered));
    vec3 background = vec3(0.002, 0.003, 0.012) + vec3(0.006, 0.009, 0.030) * exp(-length(centered) * 2.6);
    vec3 color = background + fresh.rgb * fresh.a * (0.65 + 0.12 * u_treble)
               + core * 0.36 + halo * (0.045 + 0.015 * u_energy) + wideHalo * 0.025;
    color *= vignette;
    color = color / (1.0 + max(color - vec3(0.72), vec3(0.0)) * 0.38);
    frag = vec4(color, 1.0);
}
