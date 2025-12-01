#version 430 core
// #extension GL_ARB_explicit_uniform_location : enable
out vec4 FragColor;

#define M_PI 3.1415926535897932384626433832795028841971693993751
#define FLT_MAX 3.402823466e+38
const int MAX_NEIGHBOURS = 8;

uniform int NEIGHBOURS;
layout(location = 3) uniform mat4 currProjection;
layout(location = 4) uniform vec2 viewport;
layout(location = 5) uniform bool showWeights = false;
layout(location = 6) uniform bool showDepth = false;
layout(location = 7) uniform bool wireframe = false;
layout(location = 8) uniform bool fixedGeometry = false;

layout(binding = 0) uniform sampler2DArray kTextures;
layout(binding = 1) uniform sampler2D depthmap; // Only for visualization

in vec3 viewPosNear;
float epsilon = 1e-6;

float near = 0.1; 
float far  = 100.0; 
float LinearizeDepth(float depth) 
{
    float z = depth * 2.0 - 1.0; // back to NDC 
    return (2.0 * near * far) / (far + near - z * (far - near));	
}

void main()
{
    if (wireframe)
    {
        FragColor = vec4(1.0, 0.8, 0.0, 1.0);
        return;
    }

    // if fixed geometry (i.e. COLMAP reconstruction). The TexCoords just come from the fragment position
    vec3 viewPt;
    float depth;
    vec2 texcoord = gl_FragCoord.xy / viewport; 
    if (fixedGeometry)
    {
        viewPt = viewPosNear;
        depth = gl_FragCoord.z;
    }
    else
    {
        depth = abs(float(texture(depthmap, texcoord)));
        viewPt = viewPosNear * abs(depth / viewPosNear.z); // depth is negative in view space;
    }

    if (showDepth)
    {
        vec4 ndc = currProjection * vec4(viewPt, 1.0);
        ndc = ndc / ndc.w;
        ndc = ndc * 0.5 + 0.5;
        float depthValue = LinearizeDepth(ndc.z) / far;
        FragColor = vec4(depthValue, depthValue, depthValue, 1.0);
        return;
    }
    
    vec4 normalizedKColors[MAX_NEIGHBOURS];
    vec4 unnormalizedKColors[MAX_NEIGHBOURS];
    int max_idx = -1;
    for(int c=0; c<NEIGHBOURS; c++)
    {
        vec4 texVal = texture(kTextures, vec3(texcoord, float(c)));
        if (texVal.w >= FLT_MAX) break;
        else max_idx = c;
        unnormalizedKColors[c] = texVal;
        normalizedKColors[c] = texVal;
    }
    
    if (max_idx == -1) discard;

    // avoid numerical precission issues
    float diffThresh = 1.000001 * normalizedKColors[max_idx].w;
    float sumWeights = 0.0;
    for(int c=0; c<max_idx + 1; c++)
    {
        float weight = normalizedKColors[c].w / diffThresh;
        normalizedKColors[c].w = max(0, 1 - weight);
        sumWeights += normalizedKColors[c].w;
    }
    
    vec4 finalColor = vec4(0.0, 0.0, 0.0, 1.0);
    for(int c=0; c<max_idx + 1; c++)
    {
        if (max_idx == 0) normalizedKColors[c].w = 1.0;
        else
        {
            float nweight = normalizedKColors[c].w / sumWeights;
            normalizedKColors[c].w = clamp(nweight, 0.0, 1.0);
        }
        
        finalColor.xyz += normalizedKColors[c].xyz * normalizedKColors[c].w;
    }
    
    if (showWeights)
    {
        if (max_idx == 0)
            FragColor = vec4(normalizedKColors[0].w, 0.0, 0.0, 1.0);
        else if (max_idx == 1)
            FragColor = vec4(normalizedKColors[0].w, normalizedKColors[1].w, 0.0, 1.0);
        else
            FragColor = vec4(normalizedKColors[0].w, normalizedKColors[1].w, normalizedKColors[2].w, 1.0);
        // FragColor = vec4(sumWeights, sumWeights, sumWeights, 1.0);   
        // vec4 check1 = vec4(1.0, 0.0, 0.0, 0.5);
        // vec4 check2 = vec4(0.0, 1.0, 0.0, 0.5);
        // FragColor = check1 + check2;
    }
    else{
        FragColor = finalColor;
    }
}
