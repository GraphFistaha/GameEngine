#version 430 core
#include <Shaders/Textures/MaterialTexture.frag>

in vec2 uv;
out vec4 fragColor;

void main()
{
    // Preview the tangent-space normal map beside the diffuse image.
    vec4 diffuse = material_diffuse(uv);
    vec3 normal = material_normal(uv);
    fragColor = uv.x < 0.5 ? diffuse : vec4(normal * 0.5 + 0.5, 1.0);
}
