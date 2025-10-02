#version 450 core

// Compute average luminance for auto-exposure

in vec2 v_texCoord;
out vec4 FragColor;

uniform sampler2D u_hdrTexture;

float luminance(vec3 color) {
    return dot(color, vec3(0.2126, 0.7152, 0.0722));
}

void main() {
    // Simple average luminance (for 1x1 output)
    // In production: use compute shader with parallel reduction
    
    vec3 color = texture(u_hdrTexture, v_texCoord).rgb;
    float lum = luminance(color);
    
    FragColor = vec4(lum, 0.0, 0.0, 1.0);
}