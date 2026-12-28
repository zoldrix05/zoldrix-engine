#version 450
layout(location = 0) in vec3 surfaceColor;
layout(location = 1) in vec3 worldNormal;
layout(location = 2) in float distanceToCamera;
layout(location = 3) in float glow;
layout(location = 0) out vec4 outColor;
void main() {
    vec3 n = normalize(worldNormal);
    float diffuse = max(dot(n, normalize(vec3(-0.4, 0.85, 0.3))), 0);
    float sky = 0.24 + 0.12 * max(n.y, 0);
    vec3 lit = surfaceColor * (vec3(sky) + diffuse * vec3(0.85, 0.81, 0.70));
    lit = mix(lit, surfaceColor * 1.2, clamp(glow, 0, 1));
    float fog = smoothstep(15, 48, distanceToCamera) * 0.65;
    outColor = vec4(mix(lit, vec3(0.075, 0.12, 0.14), fog), 1);
}
