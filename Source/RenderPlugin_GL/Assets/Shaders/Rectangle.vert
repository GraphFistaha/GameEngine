#version 330 core

uniform vec4 uRect;

const vec2 corners[6] = vec2[](
    vec2(0, 0), vec2(1, 0), vec2(0, 1),
    vec2(0, 1), vec2(1, 0), vec2(1, 1)
);

void main()
{
    vec2 position = uRect.xy + corners[gl_VertexID] * uRect.zw;
    gl_Position = vec4(position.x, -position.y, 0, 1);
}
