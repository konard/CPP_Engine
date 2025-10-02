#version 330 core

in vec2 TexCoord;
out vec4 FragColor;

uniform sampler2D u_inputTexture;
uniform int u_sampleCount;
uniform float u_sigma_spatial;
uniform float u_sigma_range;

// Simple bilateral filter
void main() {
    vec2 texelSize = 1.0 / vec2(textureSize(u_inputTexture, 0));
    
    vec3 centerColor = texture(u_inputTexture, TexCoord).rgb;
    
    vec3 sum = vec3(0.0);
    float weightSum = 0.0;
    
    int radius = 2;
    
    for (int x = -radius; x <= radius; x++) {
        for (int y = -radius; y <= radius; y++) {
            vec2 offset = vec2(x, y) * texelSize;
            vec3 sampleColor = texture(u_inputTexture, TexCoord + offset).rgb;
            
            // Spatial weight (Gaussian)
            float spatial_dist = length(vec2(x, y));
            float spatial_weight = exp(-spatial_dist * spatial_dist / (2.0 * u_sigma_spatial * u_sigma_spatial));
            
            // Range weight (color similarity)
            float color_dist = length(sampleColor - centerColor);
            float range_weight = exp(-color_dist * color_dist / (2.0 * u_sigma_range * u_sigma_range));
            
            float weight = spatial_weight * range_weight;
            
            sum += sampleColor * weight;
            weightSum += weight;
        }
    }
    
    vec3 denoised = sum / max(weightSum, 0.0001);
    
    FragColor = vec4(denoised, 1.0);
}