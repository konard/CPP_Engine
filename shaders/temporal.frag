#version 330 core

in vec2 TexCoord;
out vec4 FragColor;

uniform sampler2D u_currentFrame;  // New sample
uniform sampler2D u_historyFrame;  // Accumulated history
uniform int u_frameCount;

void main() {
    vec3 current = texture(u_currentFrame, TexCoord).rgb;
    vec3 history = texture(u_historyFrame, TexCoord).rgb;
    
    // Weighted temporal accumulation (exponential moving average)
    float alpha = 1.0 / float(u_frameCount + 1);
    vec3 accumulated = mix(history, current, alpha);
    
    // Clamp to prevent NaN/Inf
    accumulated = clamp(accumulated, vec3(0.0), vec3(100.0));
    
    // ACES tone mapping
    const float a = 2.51;
    const float b = 0.03;
    const float c = 2.43;
    const float d = 0.59;
    const float e = 0.14;
    vec3 color = (accumulated * (a * accumulated + b)) / (accumulated * (c * accumulated + d) + e);
    color = clamp(color, 0.0, 1.0);
    
    // Gamma correction
    color = pow(color, vec3(1.0 / 2.2));
    
    FragColor = vec4(color, 1.0);
}