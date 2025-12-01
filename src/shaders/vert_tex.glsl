#version 430 core

#define M_PI 3.1415926535897932384626433832795028841971693993751

layout(location=0) in vec2 vertices;
layout(location=1) in vec2 aTexCoord;

out vec2 TexCoord;

void main()
{
    gl_Position = vec4(vertices.x, vertices.y, 0.0, 1.0);
    TexCoord = aTexCoord;
}