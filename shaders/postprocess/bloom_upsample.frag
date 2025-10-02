#version 330 core

in vec2 TexCoord;
out vec4 FragColor;

uniform sampler2D u_sourceTexture;
uniform float u_filterRadius;

// Tent filter (3x3 weighted sampling)
void main() {
    vec2 texelSize = u_filterRadius / vec2(textureSize(u_sourceTexture, 0));
    
    vec3 result = vec3(0.0);
    
    // 9-tap tent filter
    result += texture(u_sourceTexture, TexCoord + vec2(-1, -1) * texelSize).rgb * 0.0625;
    result += texture(u_sourceTexture, TexCoord + vec2( 0, -1) * texelSize).rgb * 0.125;
    result += texture(u_sourceTexture, TexCoord + vec2( 1, -1) * texelSize).rgb * 0.0625;
    
    result += texture(u_sourceTexture, TexCoord + vec2(-1,  0) * texelSize).rgb * 0.125;
    result += texture(u_sourceTexture, TexCoord + vec2( 0,  0) * texelSize).rgb * 0.25;
    result += texture(u_sourceTexture, TexCoord + vec2( 1,  0) * texelSize).rgb * 0.125;
    
    result += texture(u_sourceTexture, TexCoord + vec2(-1,  1) * texelSize).rgb * 0.0625;
    result += texture(u_sourceTexture, TexCoord + vec2( 0,  1) * texelSize).rgb * 0.125;
    result += texture(u_sourceTexture, TexCoord + vec2( 1,  1) * texelSize).rgb * 0.0625;
    
    FragColor = vec4(result, 1.0);
}