#version 450 core

layout(location = 0) out float out_variance;
layout(location = 1) out uint out_sample_count;

in vec2 v_texcoord;

uniform sampler2D u_current_color;
uniform sampler2D u_history_color;
uniform sampler2D u_prev_sample_count;

uniform int u_frame_count;
uniform float u_variance_threshold;
uniform int u_min_samples;
uniform int u_max_samples;

float luminance(vec3 color) {
    return dot(color, vec3(0.2126, 0.7152, 0.0722));
}

void main() {
    vec3 current = texture(u_current_color, v_texcoord).rgb;
    vec3 history = texture(u_history_color, v_texcoord).rgb;
    
    float current_lum = luminance(current);
    float history_lum = luminance(history);
    
    // Compute variance as normalized difference
    float variance = abs(current_lum - history_lum) / max(history_lum, 0.001);
    
    // Read previous sample count
    uint prev_samples = texture(u_prev_sample_count, v_texcoord).r;
    
    // Determine if we need more samples
    uint new_sample_count = prev_samples;
    
    if (variance > u_variance_threshold && prev_samples < u_max_samples) {
        new_sample_count = min(prev_samples + 1, u_max_samples);
    } else if (variance < u_variance_threshold * 0.5 && prev_samples > u_min_samples) {
        new_sample_count = max(prev_samples - 1, u_min_samples);
    }
    
    out_variance = variance;
    out_sample_count = new_sample_count;
}