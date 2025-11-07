#pragma once
#include "../nclgl/OGLRenderer.h"
#include "../nclgl/SceneNode.h"

class Camera;
class Mesh;
class HeightMap;

class Renderer : public OGLRenderer {
public:
    Renderer(Window& parent);
    ~Renderer(void);

    void RenderScene() override;
    void UpdateScene(float dt) override;

    void BlurControl(bool sizing);
    void TimeSkip(bool skip);

protected:
    void FillBuffers();       // G-Buffer Fill Render Pass
    void DrawPointLights();   // Lighting Render Pass
    void DrawSkybox();
    void CombineBuffers();    // Combination Render Pass
    void DrawWater();
    void DrawPostProcess();

    void PresentScene();


    void GenerateScreenTexture(GLuint& into, bool depth = false);

    Shader* sceneShader;      // Shader to fill our GBuffers
    Shader* pointlightShader; // Shader to calculate lighting
    Shader* combineShader;    // Shader to stick it all together
    Shader* skyboxShader;
    Shader* reflectShader;

    GLuint bufferFBO;         // FBO for our G-Buffer pass
    GLuint bufferColourTex;   // Albedo goes here
    GLuint bufferNormalTex;   // Normals go here
    GLuint bufferDepthTex;    // Depth goes here

    GLuint pointLightFBO;     // FBO for our lighting pass
    GLuint lightDiffuseTex;   // Store diffuse lighting
    GLuint lightSpecularTex;  // Store specular lighting
    GLuint skyboxTex;
    GLuint skyboxFBO;

    HeightMap* heightMap;     // Terrain
    Light* pointLights;       // Array of lighting data
    Mesh* sphere;             // Light volume mesh
    Mesh* castle;
    Mesh* quad;               // Full-screen quad
    Camera* camera;           // Our usual camera

    Matrix4 castleTransform;

    GLuint earthTex;
    GLuint earthBump;
    GLuint castleTex;
    GLuint castleBump;
    GLuint cubeMap;
    GLuint waterTex;

    float waterRotate;
    float waterCycle;

    // Post processing
    GLuint processFBO;
    GLuint blurColourTex[2];
    Shader* blurShader;
    int POST_PASSES = 1;

    SceneNode* root;          // Root of the scene graph
    SceneNode* terrainNode;   // Height map node
    SceneNode* castleNode;    // Castle node

};
