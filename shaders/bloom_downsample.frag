#version 450 core

in vec2 v_texCoord;
out vec4 FragColor;

uniform sampler2D u_sourceTexture;
uniform vec2 u_texelSize;

// 13-tap downsampling (better quality)
void main() {
    vec3 a = texture(u_sourceTexture, v_texCoord + vec2(-2.0, -2.0) * u_texelSize).rgb;
    vec3 b = texture(u_sourceTexture, v_texCoord + vec2( 0.0, -2.0) * u_texelSize).rgb;
    vec3 c = texture(u_sourceTexture, v_texCoord + vec2( 2.0, -2.0) * u_texelSize).rgb;
    
    vec3 d = texture(u_sourceTexture, v_texCoord + vec2(-2.0,  0.0) * u_texelSize).rgb;
    vec3 e = texture(u_sourceTexture, v_texCoord).rgb;
    vec3 f = texture(u_sourceTexture, v_texCoord + vec2( 2.0,  0.0) * u_texelSize).rgb;
    
    vec3 g = texture(u_sourceTexture, v_texCoord + vec2(-2.0,  2.0) * u_texelSize).rgb;
    vec3 h = texture(u_sourceTexture, v_texCoord + vec2( 0.0,  2.0) * u_texelSize).rgb;
    vec3 i = texture(u_sourceTexture, v_texCoord + vec2( 2.0,  2.0) * u_texelSize).rgb;
    
    vec3 j = texture(u_sourceTexture, v_texCoord + vec2(-1.0, -1.0) * u_texelSize).rgb;
    vec3 k = texture(u_sourceTexture, v_texCoord + vec2( 1.0, -1.0) * u_texelSize).rgb;
    vec3 l = texture(u_sourceTexture, v_texCoord + vec2(-1.0,  1.0) * u_texelSize).rgb;
    vec3 m = texture(u_sourceTexture, v_texCoord + vec2( 1.0,  1.0) * u_texelSize).rgb;
    
    vec3 color = (a + c + g + i) * 0.03125 +
                 (b + d + f + h) * 0.0625 +
                 (e) * 0.125 +
                 (j + k + l + m) * 0.125;
    
    FragColor = vec4(color, 1.0);
}