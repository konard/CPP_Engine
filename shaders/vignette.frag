#version 450 core

in vec2 v_texCoord;
out vec4 FragColor;

uniform sampler2D u_colorTexture;
uniform float u_intensity;
uniform float u_smoothness;
uniform vec2 u_resolution;

void main() {
    vec2 uv = v_texCoord;
    vec3 color = texture(u_colorTexture, uv).rgb;
    
    vec2 center = vec2(0.5);
    float dist = length(uv - center);
    
    float vignette = smoothstep(0.8, 0.8 - u_smoothness, dist);
    vignette = mix(1.0, vignette, u_intensity);
    
    color *= vignette;
    
    FragColor = vec4(color, 1.0);
}