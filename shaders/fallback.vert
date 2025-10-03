#version 450 core

layout(location = 0) in vec2 a_position;
layout(location = 1) in vec2 a_texCoord;

out vec2 TexCoord;

void main() {
    TexCoord = a_texCoord;
    gl_Position = vec4(a_position, 0.0, 1.0);
}