#version 430 core

#define M_PI 3.1415926535897932384626433832795028841971693993751
#define FLT_MAX 3.402823466e+38
const int MAX_NEIGHBOURS = 8;
const int MAX_NEIGHBOURS_ADD1 = 9;

uniform int NEIGHBOURS;
uniform mat4 currViewInv;
uniform mat4 currProjectionInv;
uniform mat4 srcView;
uniform mat4 srcProjection;
uniform bool flipY;

// MAX NEIGHBOURS = 8
layout(location = 0) out vec4 outColor0;
layout(location = 1) out vec4 outColor1;
layout(location = 2) out vec4 outColor2;
layout(location = 3) out vec4 outColor3;
layout(location = 4) out vec4 outColor4;
layout(location = 5) out vec4 outColor5;
layout(location = 6) out vec4 outColor6;
layout(location = 7) out vec4 outColor7;

layout(binding = 0) uniform sampler2D srcImage;
layout(binding = 1) uniform sampler2D depthmap;
layout(binding = 2) uniform sampler2DArray kTextures;

in vec2 texCoord;
in vec4 vCoord;
float LAMBDA_RES = 0.1;
float epsilon = 1e-6;

void twoSort(inout vec4 candidates[MAX_NEIGHBOURS_ADD1])
{
    for (int n = MAX_NEIGHBOURS; n >=0 ; --n)
    {
        for (int i = 0; i < n; ++i)
        {
            vec4 a = candidates[i];
            vec4 b = candidates[i+1];
            if (a.w > b.w) {
                // swap
                candidates[i]   = b;
                candidates[i+1] = a;
            }
        }
    }
}

vec2 worldToTex(vec3 worldPt, mat4 View, mat4 Proj)
{
    vec4 UnclipPt = Proj * View * vec4(worldPt, 1.0);
    vec3 ClipPt = UnclipPt.xyz / UnclipPt.w;
    vec2 Tex = ClipPt.xy * 0.5 + 0.5;
    Tex.y = 1.0 - Tex.y;
    return Tex;
}

bool inside(vec3 worldPt, mat4 View, mat4 Proj)
{
    vec4 UnclipPt = Proj * View * vec4(worldPt, 1.0);
    vec3 ClipPt = UnclipPt.xyz / UnclipPt.w;
    if (abs(ClipPt.x) > 1.0 || abs(ClipPt.y) > 1.0 || abs(ClipPt.z) > 1.0)
        return false;
    return true;
}

float angleDiff(vec3 worldPt, vec3 cCam, vec3 sCam)
{
    vec3 cDir = normalize(cCam - worldPt);
    vec3 sDir = normalize(sCam - worldPt);
    return max(0, acos(dot(cDir, sDir)));
}

float resDiff(vec3 worldPt, vec3 cCam, vec3 sCam)
{
    return max(0, length(sCam - worldPt) - length(cCam - worldPt));
}

void main()
{
    vec4 actual_color = vec4(0.0, 0.0, 0.0, FLT_MAX);

    // camera positions
    vec3 cCamPos = currViewInv[3].xyz;
    vec3 sCamPos = inverse(srcView)[3].xyz;

    // Preassign in case the current fragment does not get a new value
    outColor0 = texture(kTextures, vec3(texCoord, float(0)));
    outColor1 = texture(kTextures, vec3(texCoord, float(1)));
    outColor2 = texture(kTextures, vec3(texCoord, float(2)));
    outColor3 = texture(kTextures, vec3(texCoord, float(3)));
    outColor4 = texture(kTextures, vec3(texCoord, float(4)));
    outColor5 = texture(kTextures, vec3(texCoord, float(5)));
    outColor6 = texture(kTextures, vec3(texCoord, float(6)));
    outColor7 = texture(kTextures, vec3(texCoord, float(7)));

    float depth = float(texture(depthmap, texCoord));
    if (abs(depth) < epsilon) discard;
    vec4 camPt = currProjectionInv * vCoord;
    camPt /= camPt.w;
    camPt = camPt * abs(depth / camPt.z);
    vec3 worldPt = (currViewInv * vec4(camPt.xyz, 1.0)).xyz;


    if (inside(worldPt, srcView, srcProjection))
    {
        vec2 srcTexCoord = worldToTex(worldPt, srcView, srcProjection);
        vec4 rgbd_source = texture(srcImage, srcTexCoord);
        // If view matrix flips y axis we need to flip depth texture as well
        vec4 rgbd_source_flip;
        if (flipY)
            rgbd_source_flip = texture(srcImage, vec2(srcTexCoord.x, 1-srcTexCoord.y));
        else
            rgbd_source_flip = rgbd_source;

        vec4 viewPt = srcView * vec4(worldPt, 1.0);
        // Occlusion test!
        if (!(abs(viewPt.z - rgbd_source_flip.w) < 0.1)) return;

        actual_color.xyz = rgbd_source.xyz;
        float totalDiff = angleDiff(worldPt, cCamPos, sCamPos) + LAMBDA_RES * resDiff(worldPt, cCamPos, sCamPos);
        actual_color.w = totalDiff;

        vec4 kColors[MAX_NEIGHBOURS_ADD1];
        for (int j=0; j < MAX_NEIGHBOURS; j++)
        {
            vec4 kc = texture(kTextures, vec3(texCoord, float(j)));
            kColors[j] = kc;
        }
        kColors[MAX_NEIGHBOURS] = actual_color;

        twoSort(kColors);

        outColor0 = kColors[0];
        outColor1 = kColors[1]; 
        outColor2 = kColors[2]; 
        outColor3 = kColors[3];
        outColor4 = kColors[4];
        outColor5 = kColors[5];
        outColor6 = kColors[6];
        outColor7 = kColors[7];
    }
}
