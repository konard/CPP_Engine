#version 450 core

out vec4 FragColor;

uniform vec3 u_wireframeColor;

void main() {
    FragColor = vec4(u_wireframeColor, 1.0);
}