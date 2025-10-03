#version 450 core

in vec2 v_texCoord;
out vec4 FragColor;

uniform sampler2D u_inputTexture;
uniform float u_filterRadius;
uniform vec2 u_texelSize;

const float SIGMA_SPATIAL = 1.0;
const float SIGMA_COLOR = 0.1;

float gaussian(float x, float sigma) {
    return exp(-(x * x) / (2.0 * sigma * sigma));
}

void main() {
    vec2 uv = v_texCoord;
    vec3 center_color = texture(u_inputTexture, uv).rgb;
    float center_luminance = dot(center_color, vec3(0.299, 0.587, 0.114));
    
    vec3 sum = vec3(0.0);
    float total_weight = 0.0;
    
    int radius = int(u_filterRadius);
    
    for (int y = -radius; y <= radius; ++y) {
        for (int x = -radius; x <= radius; ++x) {
            vec2 offset = vec2(x, y) * u_texelSize;
            vec3 sample_color = texture(u_inputTexture, uv + offset).rgb;
            float sample_luminance = dot(sample_color, vec3(0.299, 0.587, 0.114));
            
            float spatial_dist = length(vec2(x, y));
            float color_dist = abs(sample_luminance - center_luminance);
            
            float spatial_weight = gaussian(spatial_dist, SIGMA_SPATIAL * u_filterRadius);
            float color_weight = gaussian(color_dist, SIGMA_COLOR);
            
            float weight = spatial_weight * color_weight;
            
            sum += sample_color * weight;
            total_weight += weight;
        }
    }
    
    vec3 denoised = sum / max(total_weight, 0.0001);
    
    FragColor = vec4(denoised, 1.0);
}