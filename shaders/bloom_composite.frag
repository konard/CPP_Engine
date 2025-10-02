#version 450 core

in vec2 TexCoord;
out vec4 FragColor;

uniform sampler2D u_hdrTexture;
uniform sampler2D u_bloomTexture;
uniform float u_bloomIntensity;

void main() {
    vec3 hdrColor = texture(u_hdrTexture, TexCoord).rgb;
    vec3 bloomColor = texture(u_bloomTexture, TexCoord).rgb;
    
    vec3 finalColor = hdrColor + bloomColor * u_bloomIntensity;
    
    FragColor = vec4(finalColor, 1.0);
}