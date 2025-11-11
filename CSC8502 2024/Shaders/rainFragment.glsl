#version 330 core

uniform sampler2D diffuseTex;
uniform vec4 rainColor;

in vec2 fragTexCoord;
in float fragAlpha;

out vec4 fragColor;

void main() {
    vec4 texColor = texture(diffuseTex, fragTexCoord);
    
    // Use texture alpha and multiply with rain settings
    float finalAlpha = texColor.a * fragAlpha * rainColor.a;
    
    // Output rain color with calculated alpha
    fragColor = vec4(rainColor.rgb, finalAlpha);
    
    // Discard very transparent fragments to improve performance
    if (fragColor.a < 0.01) {
        discard;
    }
}