#version 450

layout(location = 0) in vec3  fragNormal;
layout(location = 1) in vec4  fragColor;
layout(location = 2) in float fragSelected;

layout(location = 0) out vec4 outColor;

layout(binding = 0) uniform GridUBO {
    mat4  model;
    mat4  view;
    mat4  proj;
    vec4  lightDir;
    float time;
    float _pad[3];
} ubo;

void main()
{
    vec3  L        = normalize(ubo.lightDir.xyz);
    float diffuse  = max(dot(normalize(fragNormal), L), 0.0);
    float lighting = 0.25 + diffuse * 0.75;

    vec3 col = fragColor.rgb * lighting;

    // Selected bars glow brighter
    if (fragSelected > 0.5)
        col = mix(col, vec3(1.0, 1.0, 0.8), 0.35);

    outColor = vec4(col, 1.0);
}
