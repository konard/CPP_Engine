#version 450 core

layout(location = 0) out vec2 out_motion;

in vec2 v_texcoord;

uniform sampler2D u_depth;
uniform mat4 u_view_proj;
uniform mat4 u_prev_view_proj;
uniform mat4 u_inv_view_proj;
uniform mat4 u_inv_prev_view_proj;

vec3 reconstruct_position(vec2 uv, float depth) {
    vec4 ndc = vec4(uv * 2.0 - 1.0, depth * 2.0 - 1.0, 1.0);
    vec4 world_pos = u_inv_view_proj * ndc;
    return world_pos.xyz / world_pos.w;
}

void main() {
    float depth = texture(u_depth, v_texcoord).r;
    
    if (depth >= 1.0) {
        out_motion = vec2(0.0);
        return;
    }
    
    vec3 world_pos = reconstruct_position(v_texcoord, depth);
    
    vec4 prev_clip = u_prev_view_proj * vec4(world_pos, 1.0);
    vec2 prev_ndc = prev_clip.xy / prev_clip.w;
    vec2 prev_uv = prev_ndc * 0.5 + 0.5;
    
    out_motion = v_texcoord - prev_uv;
}