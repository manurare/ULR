#version 430 core
// #extension GL_ARB_explicit_uniform_location : enable

#define M_PI 3.1415926535897932384626433832795028841971693993751

layout(location = 0) in vec3 position;
layout(location = 1) uniform mat4 view;
layout(location = 2) uniform mat4 projection;
vec4 viewPosition;
out float viewDepth;

void main()
{
    viewPosition = view * vec4(position, 1.0);
    viewDepth = viewPosition.z;
    gl_Position = projection * viewPosition;
}