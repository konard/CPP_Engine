#version 450 core

out vec2 v_texcoord;

void main() {
    // Fullscreen triangle trick
    // Vertex 0: (-1, -1)
    // Vertex 1: (3, -1)
    // Vertex 2: (-1, 3)
    // This covers the entire screen with a single triangle
    
    vec2 vertices[3] = vec2[3](
        vec2(-1.0, -1.0),
        vec2(3.0, -1.0),
        vec2(-1.0, 3.0)
    );
    
    vec2 texcoords[3] = vec2[3](
        vec2(0.0, 0.0),
        vec2(2.0, 0.0),
        vec2(0.0, 2.0)
    );
    
    gl_Position = vec4(vertices[gl_VertexID], 0.0, 1.0);
    v_texcoord = texcoords[gl_VertexID];
}