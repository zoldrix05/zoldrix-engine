#version 450

layout(location = 0) in vec3 fragColor;
layout(location = 1) in vec3 fragNormal;

layout(location = 0) out vec4 outColor;

void main()
{
    // Iluminación direccional simple
    vec3 lightDir = normalize(vec3(0.5, 1.0, 0.3));
    float diff = max(dot(normalize(fragNormal), lightDir), 0.0);

    // Ambient + diffuse
    vec3 ambient = 0.15 * fragColor;
    vec3 diffuse = diff * fragColor;

    outColor = vec4(ambient + diffuse, 1.0);
}
