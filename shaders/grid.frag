#version 450 core

in vec3 v_worldPos;
out vec4 FragColor;

uniform vec3 u_cameraPos;
uniform float u_fadeDistance;

void main() {
    // Grid lines
    vec2 coord = v_worldPos.xz;
    vec2 grid = abs(fract(coord - 0.5) - 0.5) / fwidth(coord);
    float line = min(grid.x, grid.y);
    
    // Thicker lines at origin
    vec2 gridOrigin = abs(fract(coord * 0.1 - 0.5) - 0.5) / fwidth(coord * 0.1);
    float lineOrigin = min(gridOrigin.x, gridOrigin.y);
    
    float gridStrength = 1.0 - min(line, 1.0);
    float originStrength = 1.0 - min(lineOrigin, 1.0);
    
    // Fade with distance
    float dist = length(v_worldPos - u_cameraPos);
    float fade = 1.0 - smoothstep(u_fadeDistance * 0.5, u_fadeDistance, dist);
    
    vec3 color = mix(vec3(0.2), vec3(0.4), originStrength);
    float alpha = max(gridStrength, originStrength * 0.5) * fade;
    
    FragColor = vec4(color, alpha);
}