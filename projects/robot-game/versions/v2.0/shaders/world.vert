#version 450
layout(binding = 0) uniform Camera { mat4 view; mat4 projection; } camera;
layout(push_constant) uniform Object { mat4 model; vec4 tint; } object;
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 color;
layout(location = 2) in vec3 normal;
layout(location = 3) in vec2 uv;
layout(location = 0) out vec3 surfaceColor;
layout(location = 1) out vec3 worldNormal;
layout(location = 2) out float distanceToCamera;
layout(location = 3) out float glow;
void main() {
    vec4 world = object.model * vec4(position, 1);
    vec4 viewed = camera.view * world;
    gl_Position = camera.projection * viewed;
    surfaceColor = color * object.tint.rgb;
    worldNormal = mat3(transpose(inverse(object.model))) * normal;
    distanceToCamera = length(viewed.xyz);
    glow = object.tint.a;
}
