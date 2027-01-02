#ifdef BINDLESS_TEXTURES
#extension GL_ARB_bindless_texture : require
#endif

#include <Shaders/Textures/Material.glsl>

flat in Material material;

#ifdef BINDLESS_TEXTURES
vec4 material_texture(uvec2 handle, vec2 uv)
{
    if (all(equal(handle, uvec2(0))))
        return vec4(1.0);

    return texture(sampler2D(handle), uv);
}
#else
#error Material textures require bindless texture support
#endif

vec4 material_diffuse(vec2 uv)
{
    return material_texture(material.diffuseTexture, uv);
}

vec3 material_normal(vec2 uv)
{
    if (all(equal(material.normalTexture, uvec2(0))))
        return vec3(0.0, 0.0, 1.0);

    return material_texture(material.normalTexture, uv).xyz * 2.0 - 1.0;
}
