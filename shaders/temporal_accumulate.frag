#version 330 core

in vec2 TexCoord;
out vec4 FragColor;

uniform sampler2D u_currentRadiance;  // Current frame PT output
uniform sampler2D u_historyRadiance;  // Previous accumulated result
uniform sampler2D u_motionVectors;    // Screen-space velocity
uniform sampler2D u_currentDepth;
uniform sampler2D u_historyDepth;

uniform int u_sampleCount;
uniform bool u_resetAccumulation;


vec2 reproject(vec2 uv) {
    vec2 motion = texture(u_motionVectors, uv).xy;
    return uv - motion;  // Previous frame UV
}

bool isValidHistory(vec2 historyUV, float currentDepth) {
    // Out of bounds
    if (any(lessThan(historyUV, vec2(0.0))) || any(greaterThan(historyUV, vec2(1.0)))) {
        return false;
    }
    
    // Depth disocclusion check
    float historyDepth = texture(u_historyDepth, historyUV).r;
    float depthDiff = abs(currentDepth - historyDepth);
    
    if (depthDiff > 0.01) {  // Disoccluded pixel
        return false;
    }
    
    return true;
}

vec3 clipAABB(vec3 color, vec3 minimum, vec3 maximum) {
    vec3 center = 0.5 * (maximum + minimum);
    vec3 extents = 0.5 * (maximum - minimum);
    
    vec3 offset = color - center;
    vec3 ts = abs(extents) / (abs(offset) + 0.0001);
    float t = min(min(ts.x, ts.y), ts.z);
    
    return center + offset * clamp(t, 0.0, 1.0);
}

void main() {
    vec3 current = texture(u_currentRadiance, TexCoord).rgb;
    float currentDepth = texture(u_currentDepth, TexCoord).r;
    
    if (u_resetAccumulation || u_sampleCount == 0) {
        FragColor = vec4(current, 1.0);
        return;
    }
    
    // Reproject to previous frame
    vec2 historyUV = reproject(TexCoord);
    
    if (!isValidHistory(historyUV, currentDepth)) {
        // No valid history → use current only
        FragColor = vec4(current, 1.0);
        return;
    }
    
    vec3 history = texture(u_historyRadiance, historyUV).rgb;
    
    // Neighborhood clamping (3x3 variance clip)
    vec3 minColor = vec3(1e10);
    vec3 maxColor = vec3(-1e10);
    vec3 m1 = vec3(0.0);
    vec3 m2 = vec3(0.0);
    
    const int radius = 1;
    int count = 0;
    
    for (int x = -radius; x <= radius; x++) {
        for (int y = -radius; y <= radius; y++) {
            vec2 offset = vec2(x, y) / textureSize(u_currentRadiance, 0);
            vec3 neighbor = texture(u_currentRadiance, TexCoord + offset).rgb;
            
            minColor = min(minColor, neighbor);
            maxColor = max(maxColor, neighbor);
            
            m1 += neighbor;
            m2 += neighbor * neighbor;
            count++;
        }
    }
    
    m1 /= float(count);
    m2 /= float(count);
    
    vec3 sigma = sqrt(max(vec3(0.0), m2 - m1 * m1));
    vec3 colorMin = m1 - sigma;
    vec3 colorMax = m1 + sigma;
    
    history = clipAABB(history, colorMin, colorMax);
    
    // Adaptive blend factor (more history = slower updates)
    float alpha = 1.0 / (float(u_sampleCount) + 1.0);
    alpha = clamp(alpha, 0.05, 0.5);  // Clamp for stability
    
    vec3 accumulated = mix(history, current, alpha);
    
    FragColor = vec4(accumulated, 1.0);
}