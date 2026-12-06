#version 330 core

out vec2 vUV;

const vec2 faceUV[6] = vec2[](
    vec2(0, 1), vec2(1, 1), vec2(1, 0),
    vec2(0, 1), vec2(1, 0), vec2(0, 0)
);

uniform mat4 uModel;
uniform mat4 uView;
uniform mat4 uProjection;

const vec3 corners[8] = vec3[](
    vec3(-0.5, -0.5, -0.5), vec3(0.5, -0.5, -0.5),
    vec3(0.5, 0.5, -0.5), vec3(-0.5, 0.5, -0.5),
    vec3(-0.5, -0.5, 0.5), vec3(0.5, -0.5, 0.5),
    vec3(0.5, 0.5, 0.5), vec3(-0.5, 0.5, 0.5)
);

const int triangles[36] = int[](
    0, 3, 2, 0, 2, 1,
    4, 5, 6, 4, 6, 7,
    0, 4, 7, 0, 7, 3,
    1, 2, 6, 1, 6, 5,
    3, 7, 6, 3, 6, 2,
    0, 1, 5, 0, 5, 4
);

void main()
{
    vec4 clip = uProjection * uView * uModel * vec4(corners[triangles[gl_VertexID]], 1);
    vUV = faceUV[gl_VertexID % 6];
    gl_Position = vec4(clip.x, -clip.y, clip.zw);
}
