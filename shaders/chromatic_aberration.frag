#version 450 core

in vec2 v_texCoord;
out vec4 FragColor;

uniform sampler2D u_colorTexture;
uniform float u_strength;
uniform vec2 u_texelSize;

void main() {
    vec2 uv = v_texCoord;
    vec2 center = vec2(0.5);
    vec2 dir = (uv - center) * 2.0;
    float dist = length(dir);
    
    float r_offset = dist * u_strength * 0.001;
    float b_offset = -dist * u_strength * 0.001;
    
    float r = texture(u_colorTexture, uv + dir * r_offset).r;
    float g = texture(u_colorTexture, uv).g;
    float b = texture(u_colorTexture, uv + dir * b_offset).b;
    
    FragColor = vec4(r, g, b, 1.0);
}