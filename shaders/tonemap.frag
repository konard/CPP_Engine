#version 450 core

in vec2 TexCoord;
out vec4 FragColor;

uniform sampler2D u_hdrTexture;
uniform float u_exposure;
uniform int u_useACES;
uniform float u_gamma;
uniform float u_contrast;
uniform float u_saturation;

vec3 acesTonemap(vec3 color) {
    const float a = 2.51;
    const float b = 0.03;
    const float c = 2.43;
    const float d = 0.59;
    const float e = 0.14;
    
    color = clamp(color, 0.0, 65535.0);
    return clamp((color * (a * color + b)) / (color * (c * color + d) + e), 0.0, 1.0);
}

vec3 reinhardTonemap(vec3 color) {
    return color / (1.0 + color);
}

vec3 applyColorGrading(vec3 color) {
    // Contrast
    color = (color - 0.5) * u_contrast + 0.5;
    
    // Saturation
    float luminance = dot(color, vec3(0.2126, 0.7152, 0.0722));
    color = mix(vec3(luminance), color, u_saturation);
    
    return color;
}

void main() {
    vec3 hdrColor = texture(u_hdrTexture, TexCoord).rgb;
    
    if (any(isnan(hdrColor)) || any(isinf(hdrColor))) {
        FragColor = vec4(1.0, 0.0, 1.0, 1.0); 
        return;
    }
    
    // Exposure
    hdrColor *= u_exposure;
    
    // Clamp перед tonemapping
    hdrColor = clamp(hdrColor, 0.0, 65535.0);
    
    // Tonemapping
    vec3 mapped;
    if (u_useACES == 1) {
        mapped = acesTonemap(hdrColor);
    } else {
        mapped = reinhardTonemap(hdrColor);
    }
    
    // Color grading
    mapped = applyColorGrading(mapped);
    
    // Gamma correction
    mapped = pow(mapped, vec3(1.0 / u_gamma));
    
    // Final clamp
    mapped = clamp(mapped, 0.0, 1.0);
    
    FragColor = vec4(mapped, 1.0);
}