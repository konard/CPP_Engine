#version 450 core

in vec2 v_texCoord;
out vec4 FragColor;

uniform sampler2D u_hdrTexture;
uniform float u_exposure;
uniform int u_useACES;
uniform float u_gamma;
uniform float u_contrast;
uniform float u_saturation;

vec3 ACESFilm(vec3 x) {
    const float a = 2.51;
    const float b = 0.03;
    const float c = 2.43;
    const float d = 0.59;
    const float e = 0.14;
    return clamp((x * (a * x + b)) / (x * (c * x + d) + e), 0.0, 1.0);
}

vec3 reinhard(vec3 color) {
    return color / (color + 1.0);
}

void main() {
    vec3 color = texture(u_hdrTexture, v_texCoord).rgb;
    
    color *= u_exposure;
    
    if (u_useACES == 1) {
        color = ACESFilm(color);
    } else {
        color = reinhard(color);
    }
    
    color = pow(color, vec3(u_contrast));
    
    float luminance = dot(color, vec3(0.2126, 0.7152, 0.0722));
    color = mix(vec3(luminance), color, u_saturation);
    
    color = pow(color, vec3(1.0 / u_gamma));
    
    FragColor = vec4(color, 1.0);
}