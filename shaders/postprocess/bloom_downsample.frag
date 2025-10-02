#version 330 core

in vec2 TexCoord;
out vec4 FragColor;

uniform sampler2D u_sourceTexture;

// 13-tap downsampling (box filter)
void main() {
    vec2 texelSize = 1.0 / vec2(textureSize(u_sourceTexture, 0));
    
    vec3 result = vec3(0.0);
    
    // Center
    result += texture(u_sourceTexture, TexCoord).rgb * 0.125;
    
    // 4-tap cross
    result += texture(u_sourceTexture, TexCoord + vec2(-1, 0) * texelSize).rgb * 0.125;
    result += texture(u_sourceTexture, TexCoord + vec2(1, 0) * texelSize).rgb * 0.125;
    result += texture(u_sourceTexture, TexCoord + vec2(0, -1) * texelSize).rgb * 0.125;
    result += texture(u_sourceTexture, TexCoord + vec2(0, 1) * texelSize).rgb * 0.125;
    
    // 4-tap diagonal
    result += texture(u_sourceTexture, TexCoord + vec2(-1, -1) * texelSize).rgb * 0.0625;
    result += texture(u_sourceTexture, TexCoord + vec2(1, -1) * texelSize).rgb * 0.0625;
    result += texture(u_sourceTexture, TexCoord + vec2(-1, 1) * texelSize).rgb * 0.0625;
    result += texture(u_sourceTexture, TexCoord + vec2(1, 1) * texelSize).rgb * 0.0625;
    
    FragColor = vec4(result, 1.0);
}