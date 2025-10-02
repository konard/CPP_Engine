#version 450 core

in vec2 v_texCoord;
out vec4 FragColor;

uniform sampler2D u_inputTexture;
uniform float u_focusDistance;
uniform float u_aperture;
uniform vec2 u_texelSize;

const int SAMPLE_COUNT = 37;
const vec2 BOKEH_KERNEL[37] = vec2[](
    vec2(0.0, 0.0),
    vec2(1.0, 0.0), vec2(0.5, 0.866), vec2(-0.5, 0.866),
    vec2(-1.0, 0.0), vec2(-0.5, -0.866), vec2(0.5, -0.866),
    vec2(2.0, 0.0), vec2(1.5, 0.866), vec2(0.5, 1.732),
    vec2(-0.5, 1.732), vec2(-1.5, 0.866), vec2(-2.0, 0.0),
    vec2(-1.5, -0.866), vec2(-0.5, -1.732), vec2(0.5, -1.732),
    vec2(1.5, -0.866), vec2(3.0, 0.0), vec2(2.5, 0.866),
    vec2(2.0, 1.732), vec2(1.0, 2.598), vec2(0.0, 3.0),
    vec2(-1.0, 2.598), vec2(-2.0, 1.732), vec2(-2.5, 0.866),
    vec2(-3.0, 0.0), vec2(-2.5, -0.866), vec2(-2.0, -1.732),
    vec2(-1.0, -2.598), vec2(0.0, -3.0), vec2(1.0, -2.598),
    vec2(2.0, -1.732), vec2(2.5, -0.866), vec2(4.0, 0.0),
    vec2(3.5, 0.866), vec2(3.0, 1.732), vec2(2.5, 2.598)
);

void main() {
    
    vec3 color = vec3(0.0);
    float totalWeight = 0.0;
    
    float cocRadius = u_aperture * 0.01;
    
    for (int i = 0; i < SAMPLE_COUNT; i++) {
        vec2 offset = BOKEH_KERNEL[i] * cocRadius * u_texelSize;
        vec3 sampleColor = texture(u_inputTexture, v_texCoord + offset).rgb;
        
        float weight = 1.0;
        color += sampleColor * weight;
        totalWeight += weight;
    }
    
    color /= totalWeight;
    
    float blendFactor = 0.3; // Placeholder - would be calculated from depth
    vec3 originalColor = texture(u_inputTexture, v_texCoord).rgb;
    vec3 finalColor = mix(originalColor, color, blendFactor);
    
    FragColor = vec4(finalColor, 1.0);
}
