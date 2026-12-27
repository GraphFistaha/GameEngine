#version 430 core
#extension GL_ARB_shader_draw_parameters : require

layout(location = 0) in vec3 position;

layout(std430, binding = 0) readonly buffer Objects
{
    mat4 transforms[];
};

uniform mat4 uView;
uniform mat4 uProjection;

void main()
{
    int objectIndex = gl_BaseInstanceARB + gl_InstanceID;
    vec4 clip = uProjection * uView * transforms[objectIndex] * vec4(position, 1.0);
    gl_Position = vec4(clip.x, -clip.y, clip.zw);
}
