#version 330 core

uniform sampler2D diffuseTex; // Diffuse texture map
uniform sampler2D bumpTex;    // Bump map

// Fog uniforms
uniform bool fogEnabled;
uniform vec4 fogColor;
uniform float fogDensity;
uniform float fogStart;
uniform float fogEnd;
uniform vec3 cameraPos;  // ADD THIS - was missing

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
    
    // Apply fog to the diffuse output
    if (fogEnabled) {
        float distance = length(IN.worldPos - cameraPos);  // Use IN.worldPos, not worldPos
        
        // Linear fog
        float fogFactor = clamp((fogEnd - distance) / (fogEnd - fogStart), 0.0, 1.0);
        
        // Exponential fog (alternative - comment out linear and use this)
        // float fogFactor = exp(-fogDensity * distance);
        // fogFactor = clamp(fogFactor, 0.0, 1.0);
        
        fragColour0 = mix(fogColor, fragColour0, fogFactor);  // Use fragColour0, not fragColor[0]
    }
}