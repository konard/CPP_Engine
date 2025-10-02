#version 450 core


in vec2 v_texCoord;
out vec4 FragColor;

uniform sampler2D u_hdrTexture;
uniform float u_exposure;
uniform int u_useACES;
uniform float u_gamma;
uniform float u_contrast;
uniform float u_saturation;

// ACES curve fit by Stephen Hill
vec3 acesTonemap(vec3 color) {
    const float a = 2.51;
    const float b = 0.03;
    const float c = 2.43;
    const float d = 0.59;
    const float e = 0.14;
    
    color = clamp(color, 0.0, 65535.0);
    return clamp((color * (a * color + b)) / (color * (c * color + d) + e), 0.0, 1.0);
}

// Reinhard tonemapping (fallback)
vec3 reinhardTonemap(vec3 color) {
    return color / (1.0 + color);
}

// Uncharted 2 filmic tonemapping
vec3 uncharted2Tonemap(vec3 color) {
    const float A = 0.15;
    const float B = 0.50;
    const float C = 0.10;
    const float D = 0.20;
    const float E = 0.02;
    const float F = 0.30;
    
    return ((color * (A * color + C * B) + D * E) / (color * (A * color + B) + D * F)) - E / F;
}

// Color grading
vec3 applyColorGrading(vec3 color) {
    // Contrast
    color = (color - 0.5) * u_contrast + 0.5;
    
    // Saturation
    float luminance = dot(color, vec3(0.2126, 0.7152, 0.0722));
    color = mix(vec3(luminance), color, u_saturation);
    
    return color;
}

void main() {
    vec3 hdrColor = texture(u_hdrTexture, v_texCoord).rgb;
    
    // Apply exposure
    hdrColor *= u_exposure;
    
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
    
    FragColor = vec4(mapped, 1.0);
}