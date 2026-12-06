#version 330 core
#extension GL_ARB_bindless_texture : require

in vec2 vUV;
out vec4 fragColor;

layout(bindless_sampler) uniform sampler2D uPalette;

void main()
{
    fragColor = texture(uPalette, vUV);
}
