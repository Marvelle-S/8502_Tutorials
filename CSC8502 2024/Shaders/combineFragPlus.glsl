#version 330 core

uniform sampler2D diffuseTex;
uniform sampler2D diffuseLight;
uniform sampler2D specularLight;
uniform sampler2D skyboxTex;
uniform sampler2D depthTex;

in Vertex {
    vec2 texCoord;
} IN;

out vec4 fragColour;

void main(void) {
    float depth = texture(depthTex, IN.texCoord).r;
    
    // If depth is at far plane (1.0), show skybox background
    if (depth >= 0.9999) {
        fragColour = texture(skyboxTex, IN.texCoord);
    } 
    // Otherwise, show lit terrain
    else {
        vec3 diffuse = texture(diffuseTex, IN.texCoord).xyz;
        vec3 light = texture(diffuseLight, IN.texCoord).xyz;
        vec3 specular = texture(specularLight, IN.texCoord).xyz;
        
        fragColour.xyz = diffuse * 0.3;      // Ambient
        fragColour.xyz += diffuse * light;   // Diffuse lighting
        fragColour.xyz += specular *0.1;          // Specular lighting
        fragColour.a = 1.0;
    }
}