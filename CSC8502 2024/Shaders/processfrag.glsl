#version 330 core

uniform sampler2D sceneTex;
uniform int isVertical;

in Vertex {
    vec2 texCoord;
} IN;

out vec4 fragColor;

// 7-tap Gaussian weights (sum = 1.0)
const float scaleFactors[7] = float[](0.006f, 0.061f, 0.242f, 0.383f, 0.242f, 0.061f, 0.006f);

void main(void) {
    fragColor = vec4(0.0, 0.0, 0.0, 1.0);

    vec2 delta = vec2(0.0);
    if (isVertical == 1) {
        delta = dFdy(IN.texCoord);
    } else {
        delta = dFdx(IN.texCoord);
    }

    for (int i = 0; i < 7; ++i) {
        vec2 offset = delta * float(i - 3);
        vec4 tmp = texture(sceneTex, IN.texCoord + offset);
        fragColor += tmp * scaleFactors[i];
    }
}
