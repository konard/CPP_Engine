#version 450 core

layout(location = 0) in vec3 a_position;
layout(location = 1) in vec3 a_normal;

uniform mat4 u_model;
uniform mat4 u_view;
uniform mat4 u_projection;
uniform float u_thickness;

void main() {
    vec3 position = a_position + a_normal * u_thickness * 0.01;
    gl_Position = u_projection * u_view * u_model * vec4(position, 1.0);
}