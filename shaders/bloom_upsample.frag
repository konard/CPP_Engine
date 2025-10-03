#version 450 core

in vec2 v_texCoord;
out vec4 FragColor;

uniform sampler2D u_sourceTexture;
uniform vec2 u_texelSize;
uniform float u_filterRadius;

void main() {
    vec4 d = u_texelSize.xyxy * vec4(-1.0, -1.0, 1.0, 1.0) * u_filterRadius;
    
    vec3 s = vec3(0.0);
    
    s += texture(u_sourceTexture, v_texCoord + d.xy).rgb * 0.0625;
    s += texture(u_sourceTexture, v_texCoord + d.zy).rgb * 0.0625;
    s += texture(u_sourceTexture, v_texCoord + d.xw).rgb * 0.0625;
    s += texture(u_sourceTexture, v_texCoord + d.zw).rgb * 0.0625;
    
    s += texture(u_sourceTexture, v_texCoord + vec2(d.x, 0.0)).rgb * 0.125;
    s += texture(u_sourceTexture, v_texCoord + vec2(d.z, 0.0)).rgb * 0.125;
    s += texture(u_sourceTexture, v_texCoord + vec2(0.0, d.y)).rgb * 0.125;
    s += texture(u_sourceTexture, v_texCoord + vec2(0.0, d.w)).rgb * 0.125;
    
    s += texture(u_sourceTexture, v_texCoord).rgb * 0.25;
    
    FragColor = vec4(s, 1.0);
}