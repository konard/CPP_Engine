#version 330 core

in vec2 TexCoord;
out vec4 FragColor;

uniform sampler2D u_accumTexture;
uniform int u_sampleCount;

void main() {
    // Read TOTAL accumulated radiance (not averaged yet!)
    vec3 accum = texture(u_accumTexture, TexCoord).rgb;
    
    // Average by TOTAL sample count (not per-frame SPP!)
    vec3 color = accum / float(max(u_sampleCount, 1));
    
    // ACES Filmic tone mapping
    const float a = 2.51f;
    const float b = 0.03f;
    const float c = 2.43f;
    const float d = 0.59f;
    const float e = 0.14f;
    color = clamp((color * (a * color + b)) / (color * (c * color + d) + e), 0.0, 1.0);
    
    // Gamma correction
    color = pow(color, vec3(1.0 / 2.2));
    
    FragColor = vec4(color, 1.0);
}