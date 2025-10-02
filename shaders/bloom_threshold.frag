#version 330 core

in vec2 TexCoord;
out vec4 FragColor;

uniform sampler2D u_sourceTexture;
uniform float u_threshold;

float luminance(vec3 color) {
    return dot(color, vec3(0.2126, 0.7152, 0.0722));
}

void main() {
    vec3 color = texture(u_sourceTexture, TexCoord).rgb;
    
    float brightness = luminance(color);
    
    // Soft threshold (smooth transition)
    float knee = 0.5;
    float soft = brightness - u_threshold + knee;
    soft = clamp(soft, 0.0, 2.0 * knee);
    soft = soft * soft / (4.0 * knee + 0.00001);
    
    float contribution = max(soft, brightness - u_threshold) / max(brightness, 0.00001);
    
    FragColor = vec4(color * contribution, 1.0);
}