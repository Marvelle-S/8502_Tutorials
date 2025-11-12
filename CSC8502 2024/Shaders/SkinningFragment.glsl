#version 330 core

uniform sampler2D diffuseTex;

in Vertex {
    vec2 texCoord;
} IN;

layout(location = 0) out vec4 fragColour0;
layout(location = 1) out vec4 fragColour1;

void main(void) {
    fragColour0 = texture(diffuseTex, IN.texCoord);
    fragColour1 = vec4(0.5, 0.5, 1.0, 1.0);
}