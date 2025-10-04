#version 450 core

layout(location = 0) out vec4 out_color;

in vec2 v_texcoord;

uniform sampler2D u_input;
uniform float u_intensity;
uniform vec2 u_resolution;

void main() {
    vec2 center = vec2(0.5);
    vec2 dir = v_texcoord - center;
    float dist = length(dir);
    
    float aberration = u_intensity * dist * dist;
    
    vec2 offset_r = dir * aberration * 1.0;
    vec2 offset_g = dir * aberration * 0.5;
    vec2 offset_b = dir * aberration * 0.0;
    
    float r = texture(u_input, v_texcoord + offset_r).r;
    float g = texture(u_input, v_texcoord + offset_g).g;
    float b = texture(u_input, v_texcoord + offset_b).b;
    
    out_color = vec4(r, g, b, 1.0);
}