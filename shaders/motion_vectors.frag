#version 450 core

in vec2 v_texCoord;
out vec2 o_motion;

uniform mat4 u_currentViewProj;
uniform mat4 u_prevViewProj;
uniform mat4 u_prevInvViewProj;

void main() {
    vec2 uv = v_texCoord;
    
    vec4 ndc = vec4(uv * 2.0 - 1.0, 0.5, 1.0);
    
    vec4 worldPos = u_prevInvViewProj * ndc;
    worldPos /= worldPos.w;
    
    vec4 prevClip = u_prevViewProj * worldPos;
    prevClip /= prevClip.w;
    
    vec4 currClip = u_currentViewProj * worldPos;
    currClip /= currClip.w;
    
    vec2 motion = (currClip.xy - prevClip.xy) * 0.5;
    
    o_motion = motion;
}