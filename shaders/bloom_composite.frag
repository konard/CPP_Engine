#version 450 core

in vec2 v_texCoord;
out vec4 FragColor;

uniform sampler2D u_hdrTexture;
uniform sampler2D u_bloomTexture;
uniform float u_bloomIntensity;

void main() {
    vec3 hdr = texture(u_hdrTexture, v_texCoord).rgb;
    vec3 bloom = texture(u_bloomTexture, v_texCoord).rgb;
    
    vec3 result = hdr + bloom * u_bloomIntensity;
    
    FragColor = vec4(result, 1.0);
}