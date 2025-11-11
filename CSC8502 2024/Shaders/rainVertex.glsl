#version 330 core

uniform mat4 modelMatrix;
uniform mat4 viewMatrix;
uniform mat4 projMatrix;

in vec3 position;
in vec2 texCoord;

out vec2 fragTexCoord;
out float fragAlpha;

void main() {
    // Get rain drop position in world space
    vec4 worldPos = modelMatrix * vec4(position, 1.0);
    
    // Calculate distance from camera for fade effect
    vec4 viewPos = viewMatrix * worldPos;
    float distance = length(viewPos.xyz);
    
    // Fade based on distance (fade out far away drops)
    fragAlpha = clamp(1.0 - (distance / 3000.0), 0.0, 1.0);
    
    // Transform to clip space
    gl_Position = projMatrix * viewPos;
    
    fragTexCoord = texCoord;
}