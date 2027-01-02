#version 430 core
#extension GL_ARB_shader_draw_parameters : require

#include <Shaders/Textures/Material.glsl>

layout(location = 0) in vec3 position;
layout(location = 1) in vec2 texcoord;

out vec2 uv;
flat out Material material;

struct InstanceData
{
    mat4 transform;
    Material material;
};

layout(std430, binding = 0) readonly buffer Objects
{
    InstanceData instances[];
};

uniform mat4 uView;
uniform mat4 uProjection;

void main()
{
    int objectIndex = gl_BaseInstanceARB + gl_InstanceID;
    uv = texcoord;
    material = instances[objectIndex].material;
    vec4 clip = uProjection * uView * instances[objectIndex].transform * vec4(position, 1.0);
    gl_Position = vec4(clip.x, -clip.y, clip.zw);
}
