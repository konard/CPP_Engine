#version 450 core

in vec2 TexCoord;
out vec4 FragColor;

void main() {
    vec3 color = vec3(TexCoord.x, TexCoord.y, 0.5);
    FragColor = vec4(color, 1.0);
}