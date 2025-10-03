#version 450 core

in vec2 v_texCoord;
out float o_luminance;

uniform sampler2D u_sourceTexture;

void main() {
    vec2 texelSize = 1.0 / textureSize(u_sourceTexture, 0);
    
    float sum = 0.0;
    sum += texture(u_sourceTexture, v_texCoord + vec2(-0.5, -0.5) * texelSize).r;
    sum += texture(u_sourceTexture, v_texCoord + vec2( 0.5, -0.5) * texelSize).r;
    sum += texture(u_sourceTexture, v_texCoord + vec2(-0.5,  0.5) * texelSize).r;
    sum += texture(u_sourceTexture, v_texCoord + vec2( 0.5,  0.5) * texelSize).r;
    
    o_luminance = sum * 0.25;
}
