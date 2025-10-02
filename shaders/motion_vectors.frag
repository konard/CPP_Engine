#version 450 core

// Generate per-pixel motion vectors for TAA

in vec2 v_texCoord;
out vec4 FragColor;

uniform mat4 u_prevViewProj;
uniform mat4 u_currViewProj;
uniform mat4 u_invCurrViewProj;

void main() {
    // Reconstruct world position from depth
    // (Simplified - real implementation needs depth buffer)
    
    vec4 clipPos = vec4(v_texCoord * 2.0 - 1.0, 0.5, 1.0);
    vec4 worldPos = u_invCurrViewProj * clipPos;
    worldPos /= worldPos.w;
    
    // Project to previous frame
    vec4 prevClipPos = u_prevViewProj * worldPos;
    prevClipPos /= prevClipPos.w;
    vec2 prevUV = prevClipPos.xy * 0.5 + 0.5;
    
    // Motion vector
    vec2 motion = v_texCoord - prevUV;
    
    FragColor = vec4(motion, 0.0, 1.0);
}