#pragma once

#include "../nclgl/OGLRenderer.h"
#include "../nclgl/Camera.h"
#include "../nclgl/Light.h"
#include "../nclgl/HeightMap.h"
#include "../nclgl/SceneNodeUpdated.h"  // Add this

const int LIGHT_NUM = 32;

class Renderer : public OGLRenderer {
public:
    Renderer(Window& parent);
    ~Renderer(void);

    void UpdateScene(float dt);
    void RenderScene();
    void BlurControl(bool increase);
    void TimeSkip(bool skip);
    void ToggleSplitScreen();
    void ToggleActiveCamera();
    Camera* GetActiveCamera();

protected:
    void DrawSkybox();
    void FillBuffers();
    void DrawPointLights();
    void CombineBuffers();
    void DrawPostProcess();
    void PresentScene();
    void SetStartTexture();
    void GenerateScreenTexture(GLuint& into, bool depth = false);

    void DrawNode(SceneNodeUpdated* n);  // Add this
    void UpdateNodeTextures(SceneNodeUpdated* node);  // Add this helper

    // Scene Graph
    SceneNodeUpdated* root;  // Add this

    // Existing members...
    Shader* sceneShader;
    Shader* pointlightShader;
    Shader* combineShader;
    Shader* skyboxShader;
    Shader* blurShader;

    GLuint bufferFBO;
    GLuint bufferColourTex;
    GLuint bufferNormalTex;
    GLuint bufferDepthTex;
    GLuint lightDiffuseTex;
    GLuint lightSpecularTex;
    GLuint skyboxTex;
    GLuint skyboxFBO;
    GLuint processFBO;
    GLuint blurColourTex[2];
    GLuint pointLightFBO;
    GLuint combinedFBO;
    GLuint combinedTex;

    HeightMap* heightMap;
    Mesh* castle;
    Mesh* sphere;
    Mesh* quad;
    Light* pointLights;
    Camera* camera;

    GLuint earthTex;
    GLuint earthBump;
    GLuint cubeMap;
    GLuint castleTex;
    GLuint castleBump;
    GLuint waterTex;

    Matrix4 castleTransform;

    int POST_PASSES = 1;

    Camera* camera2;              // Second camera
    bool splitScreenEnabled;      // Toggle split screen on/off
    int activeCamera;             // 0 = camera1, 1 = camera2
    bool independentCameraControl; // Toggle which camera to control

    void RenderViewport(Camera* cam, int x, int y, int w, int h);
};