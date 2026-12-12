#version 330 core

in vec2 vUV;
out vec4 fragColor;

uniform sampler2DArray uPalette[8];
uniform uint uTextureId;

void main()
{
    vec3 uvw = vec3(vUV, float(uTextureId >> 3u));
    switch (uTextureId & 7u)
    {
        case 0u: fragColor = texture(uPalette[0], uvw); break;
        case 1u: fragColor = texture(uPalette[1], uvw); break;
        case 2u: fragColor = texture(uPalette[2], uvw); break;
        case 3u: fragColor = texture(uPalette[3], uvw); break;
        case 4u: fragColor = texture(uPalette[4], uvw); break;
        case 5u: fragColor = texture(uPalette[5], uvw); break;
        case 6u: fragColor = texture(uPalette[6], uvw); break;
        case 7u: fragColor = texture(uPalette[7], uvw); break;
    }
}
