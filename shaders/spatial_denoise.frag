#version 450 core

// Bilateral filter for spatial denoising

in vec2 v_texCoord;
out vec4 FragColor;

uniform sampler2D u_inputTexture;
uniform int u_sampleCount;
uniform float u_sigma_spatial;
uniform float u_sigma_range;
uniform vec2 u_texelSize;

float gaussian(float x, float sigma) {
    return exp(-(x * x) / (2.0 * sigma * sigma));
}

void main() {
    vec3 centerColor = texture(u_inputTexture, v_texCoord).rgb;
    vec3 sum = vec3(0.0);
    float weightSum = 0.0;
    
    int kernelRadius = int(ceil(u_sigma_spatial * 2.0));
    
    for (int y = -kernelRadius; y <= kernelRadius; y++) {
        for (int x = -kernelRadius; x <= kernelRadius; x++) {
            vec2 offset = vec2(x, y) * u_texelSize;
            vec3 sampleColor = texture(u_inputTexture, v_texCoord + offset).rgb;
            
            // Spatial weight (distance from center)
            float spatialWeight = gaussian(length(vec2(x, y)), u_sigma_spatial);
            
            // Range weight (color difference)
            float colorDist = length(sampleColor - centerColor);
            float rangeWeight = gaussian(colorDist, u_sigma_range);
            
            float weight = spatialWeight * rangeWeight;
            
            sum += sampleColor * weight;
            weightSum += weight;
        }
    }
    
    vec3 denoisedColor = sum / max(weightSum, 0.0001);
    
    // Blend based on sample count (less denoising for more samples)
    float blendFactor = smoothstep(0.0, 64.0, float(u_sampleCount));
    vec3 finalColor = mix(denoisedColor, centerColor, blendFactor);
    
    FragColor = vec4(finalColor, 1.0);
}