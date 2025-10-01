#version 330 core

in vec2 TexCoord;
out vec4 FragColor;

uniform sampler2D u_accumTexture;  // HDR accumulated radiance
uniform int u_sampleCount;         // Total number of samples
uniform float u_exposure;          // Exposure adjustment
uniform bool u_enableACES;         // Use ACES tone mapping

vec3 ACESFilmic(vec3 x) {
    float a = 2.51;
    float b = 0.03;
    float c = 2.43;
    float d = 0.59;
    float e = 0.14;
    return clamp((x * (a * x + b)) / (x * (c * x + d) + e), 0.0, 1.0);
}

vec3 Uncharted2Tonemap(vec3 x) {
    float A = 0.15;
    float B = 0.50;
    float C = 0.10;
    float D = 0.20;
    float E = 0.02;
    float F = 0.30;
    return ((x * (A * x + C * B) + D * E) / (x * (A * x + B) + D * F)) - E / F;
}

// Reinhard Extended Tone Mapping
vec3 ReinhardExtended(vec3 v, float maxWhite) {
    vec3 numerator = v * (1.0 + (v / (maxWhite * maxWhite)));
    return numerator / (1.0 + v);
}

vec3 Reinhard(vec3 v) {
    return v / (1.0 + v);
}

// sRGB gamma correction
vec3 linearToSRGB(vec3 color) {
    return pow(color, vec3(1.0 / 2.2));
}

// Luminance calculation
float luminance(vec3 color) {
    return dot(color, vec3(0.2126, 0.7152, 0.0722));
}

void main() {
    vec3 accumColor = texture(u_accumTexture, TexCoord).rgb;
    
    vec3 avgColor = accumColor / float(max(u_sampleCount, 1));
    
    bool hasNaN = (avgColor.x != avgColor.x) || (avgColor.y != avgColor.y) || (avgColor.z != avgColor.z);
    // Inf check: abs(x) > large number
    bool hasInf = any(greaterThan(abs(avgColor), vec3(1e10)));
    
    if (hasNaN || hasInf) {
        avgColor = vec3(0.0);
    }
    
    // Clamp to reasonable range
    avgColor = clamp(avgColor, vec3(0.0), vec3(100.0));
    
    // Apply exposure
    vec3 exposedColor = avgColor * u_exposure;
    
    // Tone mapping
    vec3 toneMapped;
    if (u_enableACES) {
        toneMapped = ACESFilmic(exposedColor);
    } else {
        // Fallback to Reinhard Extended
        float maxWhite = 4.0;
        toneMapped = ReinhardExtended(exposedColor, maxWhite);
    }
    
    // Gamma correction (sRGB)
    vec3 finalColor = linearToSRGB(toneMapped);
    
    // Final safety clamp
    finalColor = clamp(finalColor, vec3(0.0), vec3(1.0));
    
    FragColor = vec4(finalColor, 1.0);
}