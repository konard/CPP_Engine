#version 450 core

// Advanced temporal accumulation with:
// - Motion vector reprojection
// - Variance-guided clamping
// - Disocclusion detection
// - Moment tracking for variance estimation

in vec2 v_texCoord;

layout(location = 0) out vec4 o_accumulated;
layout(location = 1) out vec4 o_history;
layout(location = 2) out vec4 o_moments;

uniform sampler2D u_currentFrame;
uniform sampler2D u_historyFrame;
uniform sampler2D u_motionVectors;
uniform sampler2D u_prevMoments;

uniform float u_blendFactor;
uniform int u_frameCount;
uniform vec2 u_texelSize;

uniform float u_varianceClipGamma;
uniform int u_enableVarianceClipping;
uniform float u_disocclusionThreshold;

const float EPSILON = 0.001;

// Sample with bilinear filtering
vec4 sampleCatmullRom(sampler2D tex, vec2 uv) {
    vec2 pos = uv / u_texelSize - 0.5;
    vec2 f = fract(pos);
    vec2 i = floor(pos);
    
    vec4 s0 = texelFetch(tex, ivec2(i) + ivec2(0, 0), 0);
    vec4 s1 = texelFetch(tex, ivec2(i) + ivec2(1, 0), 0);
    vec4 s2 = texelFetch(tex, ivec2(i) + ivec2(0, 1), 0);
    vec4 s3 = texelFetch(tex, ivec2(i) + ivec2(1, 1), 0);
    
    vec4 a = mix(s0, s1, f.x);
    vec4 b = mix(s2, s3, f.x);
    return mix(a, b, f.y);
}

// Compute 3x3 neighborhood statistics
void computeNeighborhood(vec2 uv, out vec3 mean, out vec3 stddev) {
    vec3 m1 = vec3(0.0);
    vec3 m2 = vec3(0.0);
    
    const int radius = 1;
    float count = 0.0;
    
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
    
    mean = m1;
    stddev = sqrt(max(m2 - m1 * m1, 0.0));
}

// Variance clipping (from Karis 2014)
vec3 clipAABB(vec3 history, vec3 mean, vec3 stddev) {
    vec3 min_val = mean - u_varianceClipGamma * stddev;
    vec3 max_val = mean + u_varianceClipGamma * stddev;
    
    vec3 center = 0.5 * (min_val + max_val);
    vec3 extent = 0.5 * (max_val - min_val) + EPSILON;
    
    vec3 offset = history - center;
    vec3 v_unit = offset / extent;
    vec3 v_abs = abs(v_unit);
    float max_comp = max(v_abs.x, max(v_abs.y, v_abs.z));
    
    if (max_comp > 1.0) {
        return center + (offset / max_comp);
    }
    
    return history;
}

// Detect disocclusion based on motion vector discontinuity
float detectDisocclusion(vec2 uv, vec2 motion) {
    vec2 mv_center = texture(u_motionVectors, uv).rg;
    
    float max_diff = 0.0;
    const int radius = 1;
    
    for (int y = -radius; y <= radius; ++y) {
        for (int x = -radius; x <= radius; ++x) {
            if (x == 0 && y == 0) continue;
            
            vec2 offset = vec2(x, y) * u_texelSize;
            vec2 mv_neighbor = texture(u_motionVectors, uv + offset).rg;
            
            float diff = length(mv_center - mv_neighbor);
            max_diff = max(max_diff, diff);
        }
    }
    
    return smoothstep(0.0, u_disocclusionThreshold, max_diff);
}

void main() {
    vec2 uv = v_texCoord;
    
    // Current frame color
    vec4 current = texture(u_currentFrame, uv);
    
    // Motion vector reprojection
    vec2 motion = texture(u_motionVectors, uv).rg;
    vec2 prev_uv = uv - motion;
    
    // Check if reprojected UV is valid
    bool valid_history = all(greaterThanEqual(prev_uv, vec2(0.0))) && 
                        all(lessThanEqual(prev_uv, vec2(1.0)));
    
    if (!valid_history || u_frameCount == 0) {
        // No valid history - use current frame
        o_accumulated = current;
        o_history = current;
        o_moments = vec4(current.rgb, dot(current.rgb, current.rgb));
        return;
    }
    
    // Sample history with bilinear filtering
    vec4 history = sampleCatmullRom(u_historyFrame, prev_uv);
    
    // Compute neighborhood statistics
    vec3 mean, stddev;
    computeNeighborhood(uv, mean, stddev);
    
    // Detect disocclusion
    float disocclusion_factor = detectDisocclusion(uv, motion);
    
    // Variance-guided clamping
    vec3 clamped_history = history.rgb;
    if (u_enableVarianceClipping != 0) {
        clamped_history = clipAABB(history.rgb, mean, stddev);
    }
    
    // Adaptive blend factor
    float alpha = u_blendFactor;
    
    // Increase blend on disocclusion
    alpha = mix(alpha, 1.0, disocclusion_factor);
    
    // Blend current and history
    vec3 accumulated = mix(clamped_history, current.rgb, alpha);
    
    // Update temporal moments for variance estimation
    vec4 prev_moments = texture(u_prevMoments, prev_uv);
    
    float moment1 = length(accumulated);
    float moment2 = dot(accumulated, accumulated);
    
    vec4 moments;
    moments.r = mix(prev_moments.r, moment1, alpha);
    moments.g = mix(prev_moments.g, moment2, alpha);
    moments.b = 0.0;
    moments.a = 0.0;
    
    // Output
    o_accumulated = vec4(accumulated, current.a);
    o_history = vec4(accumulated, current.a);
    o_moments = moments;
}