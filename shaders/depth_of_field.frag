#version 450 core

layout(location = 0) out vec4 out_color;

in vec2 v_texcoord;

uniform sampler2D u_color;
uniform sampler2D u_depth;

uniform float u_focus_distance;
uniform float u_aperture;
uniform float u_focal_length;
uniform vec2 u_resolution;

const float GOLDEN_ANGLE = 2.39996323;
const int SAMPLES = 64;

float get_coc(float depth) {
    float focus_depth = u_focus_distance;
    float coc = abs(depth - focus_depth) / focus_depth;
    coc *= u_aperture * u_focal_length;
    return clamp(coc * 0.1, 0.0, 1.0);
}

vec3 bokeh_blur(vec2 uv, float coc) {
    vec3 color = vec3(0.0);
    float total_weight = 0.0;
    
    float radius = coc * 20.0;
    float angle = 0.0;
    float rad = 1.0;
    
    for (int i = 0; i < SAMPLES; i++) {
        vec2 offset = vec2(cos(angle), sin(angle)) * rad * radius / u_resolution;
        vec2 sample_uv = uv + offset;
        
        if (sample_uv.x >= 0.0 && sample_uv.x <= 1.0 &&
            sample_uv.y >= 0.0 && sample_uv.y <= 1.0) {
            
            float sample_depth = texture(u_depth, sample_uv).r;
            float sample_coc = get_coc(sample_depth);
            
            float weight = 1.0;
            if (sample_coc < coc) {
                weight = sample_coc / coc;
            }
            
            vec3 sample_color = texture(u_color, sample_uv).rgb;
            color += sample_color * weight;
            total_weight += weight;
        }
        
        angle += GOLDEN_ANGLE;
        rad += 1.0 / float(SAMPLES);
    }
    
    return color / max(total_weight, 0.001);
}

void main() {
    float depth = texture(u_depth, v_texcoord).r;
    float coc = get_coc(depth);
    
    if (coc < 0.01) {
        out_color = vec4(texture(u_color, v_texcoord).rgb, 1.0);
    } else {
        vec3 blurred = bokeh_blur(v_texcoord, coc);
        out_color = vec4(blurred, 1.0);
    }
}