#version 330
uniform sampler2D u_previous;
uniform sampler2D u_current;
uniform float u_decay;
uniform float u_intensity;
uniform float u_step;
uniform float u_aspect;
uniform vec2 u_center;
in vec2 uv;
out vec4 frag;

void main() {
    // Let old light drift outward and rotate gently around the moving nucleus.
    vec2 p = (uv - u_center) * vec2(u_aspect, 1.0);
    float angle = -0.07 * u_step;
    p = mat2(cos(angle), sin(angle), -sin(angle), cos(angle)) * p * exp(-0.035 * u_step);
    vec2 previousUV = u_center + p / vec2(u_aspect, 1.0);
    float inside = step(0.0, previousUV.x) * step(previousUV.x, 1.0)
                 * step(0.0, previousUV.y) * step(previousUV.y, 1.0);
    vec3 oldTrail = texture(u_previous, previousUV).rgb * u_decay * inside;
    vec4 fresh = texture(u_current, vec2(uv.x, 1.0 - uv.y));
    vec3 emission = fresh.rgb * fresh.a * u_intensity;
    frag = vec4(oldTrail + emission, 1.0);
}
