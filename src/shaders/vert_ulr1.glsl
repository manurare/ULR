#version 430 core

layout(location = 0) in vec2 aVertCoord;
layout(location = 1) in vec2 aTexCoord;

out vec2 texCoord;
out vec4 vCoord;

void main()
{
    gl_Position = vec4(aVertCoord, 0.0, 1.0);
    vCoord = vec4(aVertCoord, 0.0, 1.0);
    texCoord = aTexCoord;
}