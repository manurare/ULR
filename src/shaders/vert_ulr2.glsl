#version 430 core

layout(location = 0) in vec3 aviewPosNear;
layout(location = 2) uniform mat4 currView;
layout(location = 3) uniform mat4 currProjection;
layout(location = 8) uniform bool fixedGeometry = false;

out vec3 viewPosNear;

void main()
{
    if (fixedGeometry)
    {
        viewPosNear = (currView * vec4(aviewPosNear, 1.0)).xyz;
        gl_Position = currProjection * vec4(viewPosNear, 1.0);
    }
    else
    {
        gl_Position = currProjection * vec4(aviewPosNear, 1.0);
        viewPosNear = aviewPosNear;
    }
}