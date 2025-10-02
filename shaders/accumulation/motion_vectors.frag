#version 330 core

in vec2 TexCoord;
out vec2 FragColor;

uniform mat4 u_currentVP;
uniform mat4 u_previousVP;

// Simple screen-space motion vectors (camera motion only)
void main() {
    // Reconstruct world position from depth
    // For now, simplified: just compute camera motion
    
    vec4 ndc = vec4(TexCoord * 2.0 - 1.0, 0.5, 1.0);
    
    // Current frame screen position
    vec4 current = ndc;
    
    // Reproject to previous frame
    vec4 previous = u_previousVP * inverse(u_currentVP) * current;
    previous.xy /= previous.w;
    
    // Motion vector = current - previous
    vec2 motion = current.xy - previous.xy;
    
    FragColor = motion;
}