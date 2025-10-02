#version 330 core

in vec2 TexCoord;
out vec4 FragColor;

uniform sampler2D u_hdrTexture;
uniform int u_operator;  // 0=ACES, 1=Reinhard, etc.
uniform float u_exposure;
uniform float u_whitePoint;

vec3 ACESFilmic(vec3 x) {
    float a = 2.51;
    float b = 0.03;
    float c = 2.43;
    float d = 0.59;
    float e = 0.14;
    return clamp((x * (a * x + b)) / (x * (c * x + d) + e), 0.0, 1.0);
}

vec3 Reinhard(vec3 x) {
    return x / (1.0 + x);
}

vec3 ReinhardExtended(vec3 x, float white) {
    vec3 numerator = x * (1.0 + (x / (white * white)));
    return numerator / (1.0 + x);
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

vec3 Uncharted2(vec3 color) {
    float exposureBias = 2.0;
    vec3 curr = Uncharted2Tonemap(exposureBias * color);
    vec3 whiteScale = 1.0 / Uncharted2Tonemap(vec3(u_whitePoint));
    return curr * whiteScale;
}

vec3 FilmicALU(vec3 x) {
    x = max(vec3(0.0), x - 0.004);
    x = (x * (6.2 * x + 0.5)) / (x * (6.2 * x + 1.7) + 0.06);
    return x;
}

vec3 linearToSRGB(vec3 color) {
    return pow(color, vec3(1.0 / 2.2));
}

void main() {
    vec3 hdrColor = texture(u_hdrTexture, TexCoord).rgb;
    
    // Apply exposure
    hdrColor *= u_exposure;
    
    // Tonemap
    vec3 ldrColor;
    
    if (u_operator == 0) {
        ldrColor = ACESFilmic(hdrColor);
    } else if (u_operator == 1) {
        ldrColor = Reinhard(hdrColor);
    } else if (u_operator == 2) {
        ldrColor = ReinhardExtended(hdrColor, u_whitePoint);
    } else if (u_operator == 3) {
        ldrColor = Uncharted2(hdrColor);
    } else if (u_operator == 4) {
        ldrColor = FilmicALU(hdrColor);
    } else {
        ldrColor = ACESFilmic(hdrColor);  // Default
    }
    
    // Gamma correction
    ldrColor = linearToSRGB(ldrColor);
    
    FragColor = vec4(ldrColor, 1.0);
}