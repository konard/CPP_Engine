#version 450 core

in vec2 TexCoord;
out vec4 FragColor;

uniform mat4 u_prevViewProj;
uniform mat4 u_currViewProj;
uniform mat4 u_invCurrViewProj;

void main() {
    
    vec4 clipPos = vec4(TexCoord * 2.0 - 1.0, 0.5, 1.0);
    vec4 worldPos = u_invCurrViewProj * clipPos;
    worldPos /= worldPos.w;
    
    vec4 prevClipPos = u_prevViewProj * worldPos;
    prevClipPos /= prevClipPos.w;
    vec2 prevUV = prevClipPos.xy * 0.5 + 0.5;
    
    // Motion vector
    vec2 motion = TexCoord - prevUV;
    
    FragColor = vec4(motion, 0.0, 1.0);
}