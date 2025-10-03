#version 450 core

in vec2 v_texCoord;
out vec4 FragColor;

uniform sampler2D u_hdrTexture;
uniform float u_threshold;
uniform float u_softThreshold;

void main() {
    vec3 color = texture(u_hdrTexture, v_texCoord).rgb;
    
    float brightness = max(color.r, max(color.g, color.b));
    
    float soft = brightness - u_threshold + u_softThreshold;
    soft = clamp(soft, 0.0, 2.0 * u_softThreshold);
    soft = soft * soft / (4.0 * u_softThreshold + 0.00001);
    
    float contribution = max(soft, brightness - u_threshold);
    contribution /= max(brightness, 0.00001);
    
    FragColor = vec4(color * contribution, 1.0);
}