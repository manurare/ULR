#version 430 core

#define M_PI 3.1415926535897932384626433832795028841971693993751
in float viewDepth;
layout(location = 0) out vec4 fragcolor;
layout(location = 1) out float depth;
layout(location = 2) out float visdepth;

float near = 0.1; 
float far  = 100.0; 
  
float LinearizeDepth(float depth) 
{
    float z = depth * 2.0 - 1.0; // back to NDC 
    return (2.0 * near * far) / (far + near - z * (far - near));	
}

void main()
{             
    visdepth = LinearizeDepth(gl_FragCoord.z) / far; // divide by far for demonstration
    fragcolor = vec4(0.0,1.0,0.0, 1.0);
    depth = viewDepth;
}