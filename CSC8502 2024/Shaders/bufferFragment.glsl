#version 330 core

uniform sampler2D diffuseTex; // Diffuse texture map
uniform sampler2D bumpTex;    // Bump map

in Vertex {
    vec4 colour;
    vec2 texCoord;
    vec3 normal;
    vec3 tangent;
    vec3 binormal;
    vec3 worldPos;
} IN;

layout(location = 0) out vec4 fragColour0; // Diffuse output
layout(location = 1) out vec4 fragColour1; // Normal output

void main(void) {
    mat3 TBN = mat3(normalize(IN.tangent),
                    normalize(IN.binormal),
                    normalize(IN.normal));

    vec3 normalSample = texture(bumpTex, IN.texCoord).rgb * 2.0 - 1.0;
    vec3 worldNormal = normalize(TBN * normalize(normalSample));

    fragColour0 = texture(diffuseTex, IN.texCoord);
    fragColour1 = vec4(worldNormal * 0.5 + 0.5, 1.0);
}
