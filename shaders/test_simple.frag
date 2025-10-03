#version 450 core

in vec2 v_texCoord;
out vec4 FragColor;

void main() {
    // Простой UV градиент
    vec3 color = vec3(v_texCoord.x, v_texCoord.y, 0.5);
    FragColor = vec4(color, 1.0);
}