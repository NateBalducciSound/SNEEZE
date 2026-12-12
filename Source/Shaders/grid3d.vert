#version 450

//  Per vertex
layout(location = 0) in vec3 inPos;      // unit-cube [0,1]^3
layout(location = 1) in vec3 inNormal;

//  Per instance
// xyz = base world pos col, 0, row, w = bar height
layout(location = 2) in vec4 instPosH;
// rgba base color for this row
layout(location = 3) in vec4 instColor;
// x = 1 if selected, 0 otherwise
layout(location = 4) in vec4 instFlags;

//  UBO
layout(binding = 0) uniform GridUBO {
    mat4  model;
    mat4  view;
    mat4  proj;
    vec4  lightDir;   // w unused
    float time;
    float _pad[3];
} ubo;

//   Outputs
layout(location = 0) out vec3 fragNormal;
layout(location = 1) out vec4 fragColor;
layout(location = 2) out float fragSelected;

void main()
{
    float height = max(instPosH.w, 0.02);

    // Center bar within its 1x1 cell; scale to 0.8 in X/Z, height in Y
    vec3 scaled = vec3(
        instPosH.x + 0.1 + inPos.x * 0.8,
        inPos.y * height,
        instPosH.z + 0.1 + inPos.z * 0.8
    );

    gl_Position = ubo.proj * ubo.view * ubo.model * vec4(scaled, 1.0);

    // Normals stay axis-aligned after uniform X/Z scale
    fragNormal   = inNormal;
    fragColor    = instColor;
    fragSelected = instFlags.x;
}
