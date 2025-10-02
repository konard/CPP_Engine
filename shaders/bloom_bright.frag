#version 450 core

in vec2 v_texCoord;
out vec4 FragColor;

uniform sampler2D u_hdrTexture;
uniform float u_threshold;
uniform float u_softThreshold;

// Luminance calculation
float luminance(vec3 color) {
    return dot(color, vec3(0.2126, 0.7152, 0.0722));
}

// Soft threshold (smooth transition)
float softThresholdCurve(float lum) {
    float knee = u_threshold * u_softThreshold;
    float soft = lum - u_threshold + knee;
    soft = clamp(soft, 0.0, 2.0 * knee);
    soft = (soft * soft) / (4.0 * knee + 0.00001);
    
    float contribution = max(soft, lum - u_threshold);
    contribution /= max(lum, 0.00001);
    
    return contribution;
}

void main() {
    vec3 color = texture(u_hdrTexture, v_texCoord).rgb;
    
    float lum = luminance(color);
    float contribution = softThresholdCurve(lum);
    
    vec3 brightColor = color * contribution;
    
    FragColor = vec4(brightColor, 1.0);
}
