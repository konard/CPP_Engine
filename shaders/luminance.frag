#version 450 core

in vec2 v_texCoord;
out float o_luminance;

uniform sampler2D u_hdrTexture;

const vec3 LUMINANCE_WEIGHTS = vec3(0.2126, 0.7152, 0.0722);

void main() {
    vec3 color = texture(u_hdrTexture, v_texCoord).rgb;
    float luminance = dot(color, LUMINANCE_WEIGHTS);
    o_luminance = log(luminance + 0.0001);
}