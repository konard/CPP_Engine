#version 450 core

in vec2 v_texCoord;
out vec4 FragColor;

uniform sampler2D u_colorTexture;
uniform vec2 u_texelSize;
uniform vec2 u_resolution;

uniform float u_focusDistance;
uniform float u_aperture;
uniform float u_focalLength;

const int SAMPLE_COUNT = 32;
const float GOLDEN_ANGLE = 2.39996323;

float computeCoC(float depth) {
    float coc = (u_aperture * u_focalLength * abs(depth - u_focusDistance)) / 
                (depth * (u_focusDistance - u_focalLength));
    return coc * 0.01;
}

void main() {
    vec2 uv = v_texCoord;
    
    float depth = u_focusDistance;
    float coc = computeCoC(depth);
    
    vec3 color = texture(u_colorTexture, uv).rgb;
    float totalWeight = 1.0;
    
    float radius = coc * min(u_resolution.x, u_resolution.y) * 0.05;
    
    if (radius < 1.0) {
        FragColor = vec4(color, 1.0);
        return;
    }
    
    float angle = 0.0;
    float currentRadius = 1.0;
    
    for (int i = 1; i < SAMPLE_COUNT; ++i) {
        float r = currentRadius / float(SAMPLE_COUNT);
        vec2 offset = vec2(cos(angle), sin(angle)) * r * radius * u_texelSize;
        
        vec3 sample_color = texture(u_colorTexture, uv + offset).rgb;
        float weight = 1.0;
        
        color += sample_color * weight;
        totalWeight += weight;
        
        angle += GOLDEN_ANGLE;
        currentRadius += 1.0;
    }
    
    color /= totalWeight;
    
    FragColor = vec4(color, 1.0);
}