#version 450 core

in vec2 v_texCoord;
out vec4 FragColor;

uniform sampler2D u_currentFrame;
uniform sampler2D u_historyFrame;
uniform sampler2D u_motionVectors;

uniform float u_blendFactor;
uniform int u_sampleCount;
uniform vec2 u_resolution;
uniform mat4 u_prevViewProj;
uniform mat4 u_currViewProj;

// Catmull-Rom filtering for sharper reprojection
vec3 sampleCatmullRom(sampler2D tex, vec2 uv, vec2 texelSize) {
    vec2 position = uv / texelSize;
    vec2 center = floor(position - 0.5) + 0.5;
    vec2 f = position - center;
    vec2 f2 = f * f;
    vec2 f3 = f2 * f;
    
    vec2 w0 = f2 - 0.5 * (f3 + f);
    vec2 w1 = 1.5 * f3 - 2.5 * f2 + 1.0;
    vec2 w3 = 0.5 * (f3 - f2);
    vec2 w2 = 1.0 - w0 - w1 - w3;
    
    vec2 s0 = w0 + w1;
    vec2 s1 = w2 + w3;
    
    vec2 f0 = w1 / s0;
    vec2 f1 = w3 / s1;
    
    vec2 t0 = center - 1.0 + f0;
    vec2 t1 = center + 1.0 + f1;
    
    return (texture(tex, t0 * texelSize).rgb * s0.x +
            texture(tex, vec2(t1.x, t0.y) * texelSize).rgb * s1.x) * s0.y +
           (texture(tex, vec2(t0.x, t1.y) * texelSize).rgb * s0.x +
            texture(tex, t1 * texelSize).rgb * s1.x) * s1.y;
}

// Variance clipping (reduce ghosting)
vec3 clipAABB(vec3 color, vec3 boxMin, vec3 boxMax) {
    vec3 center = 0.5 * (boxMax + boxMin);
    vec3 extents = 0.5 * (boxMax - boxMin);
    
    vec3 offset = color - center;
    vec3 ts = abs(extents) / max(abs(offset), vec3(0.0001));
    float t = min(min(ts.x, ts.y), ts.z);
    
    return center + offset * clamp(t, 0.0, 1.0);
}

void main() {
    vec2 texelSize = 1.0 / u_resolution;
    
    // Current frame sample
    vec3 currentColor = texture(u_currentFrame, v_texCoord).rgb;
    
    // Motion vector for reprojection
    vec2 motion = texture(u_motionVectors, v_texCoord).rg;
    vec2 historyUV = v_texCoord - motion;
    
    // Check if history UV is valid
    bool validHistory = all(greaterThanEqual(historyUV, vec2(0.0))) && 
                       all(lessThanEqual(historyUV, vec2(1.0)));
    
    if (!validHistory || u_sampleCount == 0) {
        // No valid history - use current frame
        FragColor = vec4(currentColor, 1.0);
        return;
    }
    
    // Sample history with high-quality filtering
    vec3 historyColor = sampleCatmullRom(u_historyFrame, historyUV, texelSize);
    
    // Neighborhood variance (3x3)
    vec3 colorMin = vec3(10000.0);
    vec3 colorMax = vec3(-10000.0);
    vec3 colorSum = vec3(0.0);
    
    for (int y = -1; y <= 1; y++) {
        for (int x = -1; x <= 1; x++) {
            vec2 offset = vec2(x, y) * texelSize;
            vec3 neighbor = texture(u_currentFrame, v_texCoord + offset).rgb;
            
            colorMin = min(colorMin, neighbor);
            colorMax = max(colorMax, neighbor);
            colorSum += neighbor;
        }
    }
    
    vec3 colorAvg = colorSum / 9.0;
    
    // Clip history to neighborhood AABB (reduce ghosting)
    historyColor = clipAABB(historyColor, colorMin, colorMax);
    
    // Adaptive blend factor based on motion
    float motionLength = length(motion);
    float adaptiveBlend = mix(u_blendFactor, 1.0, smoothstep(0.0, 0.1, motionLength));
    
    // Blend current and history
    vec3 accumulated = mix(historyColor, currentColor, adaptiveBlend);
    
    FragColor = vec4(accumulated, 1.0);
}
