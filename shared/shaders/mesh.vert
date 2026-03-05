#version 450

// View + Projection en UBO (actualizado 1 vez por frame)
layout(binding = 0) uniform ViewProj {
    mat4 view;
    mat4 projection;
} vp;

// Model matrix en push constant (actualizado por draw call, cero overhead)
layout(push_constant) uniform PushConstants {
    mat4 model;
} pc;

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inColor;
layout(location = 2) in vec3 inNormal;
layout(location = 3) in vec2 inTexCoord;

layout(location = 0) out vec3 fragColor;
layout(location = 1) out vec3 fragNormal;

void main()
{
    gl_Position = vp.projection * vp.view * pc.model * vec4(inPosition, 1.0);
    fragColor  = inColor;
    fragNormal = mat3(transpose(inverse(pc.model))) * inNormal;
}
