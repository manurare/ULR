#version 430 core
out vec4 FragColor;
  
in vec3 ourColor;
in vec2 TexCoord;

uniform sampler2D floatTexture;

void main()
{
    float float_texel = abs(float(texture(floatTexture, TexCoord.xy)));
    FragColor = vec4(float_texel, float_texel, float_texel, 1.0);
}