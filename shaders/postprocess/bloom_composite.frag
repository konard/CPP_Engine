#version 330 core

in vec2 TexCoord;
out vec4 FragColor;

uniform sampler2D u_originalTexture;
uniform sampler2D u_bloomTexture;
uniform float u_bloomIntensity;

void main() {
    vec3 original = texture(u_originalTexture, TexCoord).rgb;
    vec3 bloom = texture(u_bloomTexture, TexCoord).rgb;
    
    vec3 result = original + bloom * u_bloomIntensity;
    
    FragColor = vec4(result, 1.0);
}