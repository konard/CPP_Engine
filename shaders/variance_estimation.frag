#version 450 core

in vec2 v_texCoord;
out float o_variance;

uniform sampler2D u_currentFrame;
uniform sampler2D u_historyFrame;
uniform vec2 u_texelSize;

void main() {
    vec2 uv = v_texCoord;
    
    vec3 current = texture(u_currentFrame, uv).rgb;
    vec3 history = texture(u_historyFrame, uv).rgb;
    
    vec3 m1 = vec3(0.0);
    vec3 m2 = vec3(0.0);
    float count = 0.0;
    
    const int radius = 1;
    for (int y = -radius; y <= radius; ++y) {
        for (int x = -radius; x <= radius; ++x) {
            vec2 offset = vec2(x, y) * u_texelSize;
            vec3 sample_color = texture(u_currentFrame, uv + offset).rgb;
            
            m1 += sample_color;
            m2 += sample_color * sample_color;
            count += 1.0;
        }
    }
    
    m1 /= count;
    m2 /= count;
    
    vec3 variance = max(m2 - m1 * m1, 0.0);
    
    float luminance_variance = dot(variance, vec3(0.299, 0.587, 0.114));
    
    o_variance = luminance_variance;
}