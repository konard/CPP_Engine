#version 330 core
in vec2 TexCoord;
out vec4 FragColor;
uniform sampler2D u_source_texture;
void main() {
    vec3 color = texture(u_source_texture, TexCoord).rgb;
    color = clamp(color, vec3(0.0), vec3(1000.0));
    FragColor = vec4(color, 1.0);
}