#version 450 core

in vec2 v_texCoord;
out vec4 FragColor;

uniform sampler2D u_sourceTexture;
uniform float u_filterRadius;

// Tent filter upsampling
void main() {
    float x = u_filterRadius;
    float y = u_filterRadius;
    
    vec3 a = texture(u_sourceTexture, v_texCoord + vec2(-x,  y)).rgb;
    vec3 b = texture(u_sourceTexture, v_texCoord + vec2( 0,  y)).rgb;
    vec3 c = texture(u_sourceTexture, v_texCoord + vec2( x,  y)).rgb;
    
    vec3 d = texture(u_sourceTexture, v_texCoord + vec2(-x,  0)).rgb;
    vec3 e = texture(u_sourceTexture, v_texCoord).rgb;
    vec3 f = texture(u_sourceTexture, v_texCoord + vec2( x,  0)).rgb;
    
    vec3 g = texture(u_sourceTexture, v_texCoord + vec2(-x, -y)).rgb;
    vec3 h = texture(u_sourceTexture, v_texCoord + vec2( 0, -y)).rgb;
    vec3 i = texture(u_sourceTexture, v_texCoord + vec2( x, -y)).rgb;
    
    vec3 color = (a + c + g + i) * 0.0625 +
                 (b + d + f + h) * 0.125 +
                 e * 0.25;
    
    FragColor = vec4(color, 1.0);
}