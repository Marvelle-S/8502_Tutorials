#include "Renderer.h"
#include "../nclgl/HeightMap.h"
#include "../nclgl/Camera.h"
#include "../nclgl/Light.h"

const int LIGHT_NUM = 128;

Renderer::Renderer(Window& parent) : OGLRenderer(parent) {
    sphere = Mesh::LoadFromMeshFile("Sphere.msh");
    castle = Mesh::LoadFromMeshFile("Castle.msh");
    if (!castle) return;

    quad = Mesh::GenerateQuad();
    heightMap = new HeightMap(TEXTUREDIR"NoiseUpdated.png");

    earthTex = SOIL_load_OGL_texture(
        TEXTUREDIR"GrassMud.JPG", SOIL_LOAD_AUTO,
        SOIL_CREATE_NEW_ID, SOIL_FLAG_MIPMAPS);

    earthBump = SOIL_load_OGL_texture(
        TEXTUREDIR"GrassMudNormal.JPG", SOIL_LOAD_AUTO,
        SOIL_CREATE_NEW_ID, SOIL_FLAG_MIPMAPS);

    castleTex = SOIL_load_OGL_texture(
        TEXTUREDIR"Rocky.JPG", SOIL_LOAD_AUTO,
        SOIL_CREATE_NEW_ID, SOIL_FLAG_MIPMAPS);

    castleBump = SOIL_load_OGL_texture(
        TEXTUREDIR"RockyNormal.JPG", SOIL_LOAD_AUTO,
        SOIL_CREATE_NEW_ID, SOIL_FLAG_MIPMAPS);

    // === CUBEMAP ADDITION ===
    cubeMap = SOIL_load_OGL_cubemap(
        TEXTUREDIR"rusted_west.jpg", TEXTUREDIR"rusted_east.jpg",
        TEXTUREDIR"rusted_up.jpg", TEXTUREDIR"rusted_down.jpg",
        TEXTUREDIR"rusted_south.jpg", TEXTUREDIR"rusted_north.jpg",
        SOIL_LOAD_RGB, SOIL_CREATE_NEW_ID, 0);

    /*waterTex = SOIL_load_OGL_texture(TEXTUREDIR "water.TGA",
        SOIL_LOAD_AUTO,
        SOIL_CREATE_NEW_ID,
        SOIL_FLAG_MIPMAPS);*/

    if (!earthTex || !earthBump || !cubeMap) {
        return;
    }

    SetTextureRepeating(earthTex, true);
    SetTextureRepeating(earthBump, true);
    SetTextureRepeating(waterTex, true);

    glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);

    Vector3 heightmapSize = heightMap->GetHeightmapSize();

    castleTransform = Matrix4::Translation(heightmapSize * Vector3(0.5f, 0.0f, 0.5f)) *
        Matrix4::Scale(Vector3(10.0f, 10.0f, 10.0f)); // scale down/up as needed

    // Noding
    SceneNode* root = new SceneNode(); // Root of the entire world

    // Heightmap node
    SceneNode* terrainNode = new SceneNode(heightMap, Vector4(0.6f, 0.4f, 0.2f, 1.0f)); // Brownish color
    terrainNode->SetTransform(Matrix4::Translation(Vector3(0, 0, 0))); // World origin
    root->AddChild(terrainNode);

    // Castle node
    SceneNode* castleNode = new SceneNode(castle, Vector4(0.8f, 0.8f, 0.8f, 1.0f)); // Gray
    castleNode->SetTransform(Matrix4::Translation(Vector3(50, 10, -20))); // Position castle on terrain
    root->AddChild(castleNode);

    camera = new Camera(-45.0f, 0.0f, heightmapSize * Vector3(0.5f, 5.0f, 0.5f));

    pointLights = new Light[LIGHT_NUM];
    for (int i = 0; i < LIGHT_NUM; ++i) {
        Light& l = pointLights[i];
        l.SetPosition(Vector3(rand() % (int)heightmapSize.x,
            350.0f,
            rand() % (int)heightmapSize.z));

        l.SetColour(Vector4(0.5f + (float)(rand() / (float)RAND_MAX),
            0.5f + (float)(rand() / (float)RAND_MAX),
            0.5f + (float)(rand() / (float)RAND_MAX),
            1));
        l.SetRadius(900.0f + (rand() % 250));
    }

    sceneShader = new Shader("BumpVertex.glsl", "bufferFragment.glsl");
    pointlightShader = new Shader("pointlightvert.glsl", "pointlightfrag.glsl");
    combineShader = new Shader("combinevert.glsl", "combineFragPlus.glsl");
    skyboxShader = new Shader("skyboxVertex.glsl", "skyboxFragment.glsl");
    /*reflectShader = new Shader("reflectVertex.glsl", "reflectFragment.glsl");*/

    // === Post-Processing Setup ===
    blurShader = new Shader("TexturedVertex.glsl", "processfrag.glsl");

    if (!blurShader->LoadSuccess()) {
        std::cerr << "Failed to load blur shader!\n";
        return;
    }

    // Two color buffers for ping-pong blur
    for (int i = 0; i < 2; ++i) {
        glGenTextures(1, &blurColourTex[i]);
        glBindTexture(GL_TEXTURE_2D, blurColourTex[i]);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0,
            GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    }

    // Create FBO for post-processing
    glGenFramebuffers(1, &processFBO);
    glBindFramebuffer(GL_FRAMEBUFFER, processFBO);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, blurColourTex[0], 0);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "Failed to create processFBO!\n";
        return;
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);


    /*waterRotate = 0.0f;
    waterCycle = 0.0f;*/

    if (!sceneShader->LoadSuccess() || !pointlightShader->LoadSuccess() ||
        !combineShader->LoadSuccess()) {
        return;
    }

    glGenFramebuffers(1, &bufferFBO);
    glGenFramebuffers(1, &pointLightFBO);

    GLenum buffers[2] = {
        GL_COLOR_ATTACHMENT0,
        GL_COLOR_ATTACHMENT1
    };

    // Generate our scene depth texture ...
    GenerateScreenTexture(bufferDepthTex, true);
    GenerateScreenTexture(bufferColourTex);
    GenerateScreenTexture(bufferNormalTex);
    GenerateScreenTexture(lightDiffuseTex);
    GenerateScreenTexture(lightSpecularTex);
    GenerateScreenTexture(skyboxTex);   // RGBA texture for skybox


    glGenFramebuffers(1, &skyboxFBO);
    glBindFramebuffer(GL_FRAMEBUFFER, skyboxFBO);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, skyboxTex, 0);
    GLenum skyboxBuffers[1] = { GL_COLOR_ATTACHMENT0 };
    glDrawBuffers(1, skyboxBuffers);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        return;
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);


    // And now attach them to our FBOs
    glBindFramebuffer(GL_FRAMEBUFFER, bufferFBO);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, bufferColourTex, 0);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, bufferNormalTex, 0);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, bufferDepthTex, 0);
    glDrawBuffers(2, buffers);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        return;
    }

    glBindFramebuffer(GL_FRAMEBUFFER, pointLightFBO);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, lightDiffuseTex, 0);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, lightSpecularTex, 0);
    glDrawBuffers(2, buffers);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        return;
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glEnable(GL_BLEND);

    init = true;
}

Renderer::~Renderer(void) {
    delete sceneShader;
    delete combineShader;
    delete pointlightShader;
    delete skyboxShader;

    delete heightMap;
    delete camera;
    delete sphere;
    delete castle;
    delete quad;
    delete[] pointLights;

    delete blurShader;
    glDeleteFramebuffers(1, &processFBO);
    glDeleteTextures(2, blurColourTex);

    glDeleteTextures(1, &bufferColourTex);
    glDeleteTextures(1, &bufferNormalTex);
    glDeleteTextures(1, &bufferDepthTex);
    glDeleteTextures(1, &lightDiffuseTex);
    glDeleteTextures(1, &lightSpecularTex);

    glDeleteFramebuffers(1, &bufferFBO);
    glDeleteFramebuffers(1, &pointLightFBO);
}

void Renderer::GenerateScreenTexture(GLuint& into, bool depth) {
    glGenTextures(1, &into);
    glBindTexture(GL_TEXTURE_2D, into);

    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);

    GLuint format = depth ? GL_DEPTH_COMPONENT24 : GL_RGBA8;
    GLuint type = depth ? GL_DEPTH_COMPONENT : GL_RGBA;

    glTexImage2D(GL_TEXTURE_2D, 0,
        format, width, height, 0, type, GL_UNSIGNED_BYTE, NULL);

    glBindTexture(GL_TEXTURE_2D, 0);
}

void Renderer::UpdateScene(float dt) {
    camera->UpdateCamera(dt);

    waterRotate += dt * 2.0f;   // degrees per second
    waterCycle += dt * 0.25f;  // texture movement
}

void Renderer::RenderScene() {
    glClear(GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT);

    DrawSkybox();      // Render skybox first to separate texture
    FillBuffers();     // Render terrain
    DrawPointLights(); // Calculate lighting
    CombineBuffers();  // Composite everything

    glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, processFBO);
    glFramebufferTexture2D(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, blurColourTex[0], 0);
    glBlitFramebuffer(0, 0, width, height, 0, 0, width, height,
        GL_COLOR_BUFFER_BIT, GL_NEAREST);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    //DrawWater(); ignore for now, no idea how to do this
    DrawPostProcess();
    PresentScene();
}

void Renderer::DrawSkybox() {
    glBindFramebuffer(GL_FRAMEBUFFER, skyboxFBO);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glDepthMask(GL_FALSE);
    BindShader(skyboxShader);

    viewMatrix = camera->BuildViewMatrix();
    projMatrix = Matrix4::Perspective(1.0f, 10000.0f,
        (float)width / (float)height, 45.0f);

    UpdateShaderMatrices();

    glUniform1i(glGetUniformLocation(skyboxShader->GetProgram(), "cubeTex"), 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_CUBE_MAP, cubeMap);

    quad->Draw();
    glDepthMask(GL_TRUE);

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

//void Renderer::DrawWater() {
//    BindShader(reflectShader);
//
//    glUniform3fv(glGetUniformLocation(reflectShader->GetProgram(), "cameraPos"),
//        1, (float*)&camera->GetPosition());
//
//    glUniform1i(glGetUniformLocation(reflectShader->GetProgram(), "diffuseTex"), 0);
//    glUniform1i(glGetUniformLocation(reflectShader->GetProgram(), "cubeTex"), 2);
//
//    glActiveTexture(GL_TEXTURE0);
//    glBindTexture(GL_TEXTURE_2D, waterTex);
//
//    glActiveTexture(GL_TEXTURE2);
//    glBindTexture(GL_TEXTURE_CUBE_MAP, cubeMap);
//
//    Vector3 hSize = heightMap->GetHeightmapSize(); // size of terrain
//
//
//    // Model transform: center quad on terrain and rotate to horizontal
//    modelMatrix = Matrix4::Translation(hSize * 0.5f) *
//        Matrix4::Scale(hSize * 0.5f) *
//        Matrix4::Rotation(90, Vector3(1, 0, 0));
//
//    // Texture animation
//    textureMatrix = Matrix4::Translation(Vector3(waterCycle, 0.0f, waterCycle)) *
//        Matrix4::Scale(Vector3(10, 10, 10)) *
//        Matrix4::Rotation(waterRotate, Vector3(0, 0, 1));
//
//    UpdateShaderMatrices();
//
//    // Draw water quad
//    quad->Draw();
//}




void Renderer::FillBuffers() {
    glBindFramebuffer(GL_FRAMEBUFFER, bufferFBO);
    glClear(GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT);

    BindShader(sceneShader);
    glUniform1i(glGetUniformLocation(sceneShader->GetProgram(), "diffuseTex"), 0);
    glUniform1i(glGetUniformLocation(sceneShader->GetProgram(), "bumpTex"), 1);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, earthTex);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, earthBump);

    modelMatrix.ToIdentity();
    viewMatrix = camera->BuildViewMatrix();
    projMatrix = Matrix4::Perspective(1.0f, 30000.0f,
        (float)width / (float)height, 45.0f);
    UpdateShaderMatrices();

    heightMap->Draw();


    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, castleTex);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, castleBump);

    Vector3 heightmapSize = heightMap->GetHeightmapSize();

    castleTransform = Matrix4::Translation(heightmapSize * Vector3(0.6f, 0.9f, 0.55f)) * Matrix4::Scale(Vector3(30.0f, 30.0f, 30.0f));
    modelMatrix = castleTransform;          // set castle transform
    UpdateShaderMatrices();                 // update shader uniforms with model/view/proj/textureMatrix
    castle->Draw();

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}



void Renderer::DrawPointLights() {
    glBindFramebuffer(GL_FRAMEBUFFER, pointLightFBO);
    BindShader(pointlightShader);

    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    glBlendFunc(GL_ONE, GL_ONE);
    glCullFace(GL_FRONT);
    glDepthFunc(GL_ALWAYS);
    glDepthMask(GL_FALSE);

    glUniform1i(glGetUniformLocation(pointlightShader->GetProgram(), "depthTex"), 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, bufferDepthTex);

    glUniform1i(glGetUniformLocation(pointlightShader->GetProgram(), "normTex"), 1);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, bufferNormalTex);

    glUniform3fv(glGetUniformLocation(pointlightShader->GetProgram(), "cameraPos"), 1, (float*)&camera->GetPosition());
    glUniform2f(glGetUniformLocation(pointlightShader->GetProgram(), "pixelSize"), 1.0f / width, 1.0f / height);

    Matrix4 invViewProj = (projMatrix * viewMatrix).Inverse();
    glUniformMatrix4fv(glGetUniformLocation(pointlightShader->GetProgram(), "inverseProjView"),
        1, false, invViewProj.values);

    UpdateShaderMatrices();

    for (int i = 0; i < LIGHT_NUM; ++i) {
        Light& l = pointLights[i];
        SetShaderLight(l);
        sphere->Draw();
    }

    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glCullFace(GL_BACK);
    glDepthFunc(GL_LEQUAL);
    glDepthMask(GL_TRUE);
    glClearColor(0.2f, 0.2f, 0.2f, 1);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void Renderer::CombineBuffers() {
    BindShader(combineShader);

    modelMatrix.ToIdentity();
    viewMatrix.ToIdentity();
    projMatrix.ToIdentity();
    UpdateShaderMatrices();

    // Terrain color
    glUniform1i(glGetUniformLocation(combineShader->GetProgram(), "diffuseTex"), 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, bufferColourTex);

    // Lighting
    glUniform1i(glGetUniformLocation(combineShader->GetProgram(), "diffuseLight"), 1);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, lightDiffuseTex);

    glUniform1i(glGetUniformLocation(combineShader->GetProgram(), "specularLight"), 2);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, lightSpecularTex);

    // Skybox background
    glUniform1i(glGetUniformLocation(combineShader->GetProgram(), "skyboxTex"), 3);
    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_2D, skyboxTex);

    // Depth buffer to know where to show skybox
    glUniform1i(glGetUniformLocation(combineShader->GetProgram(), "depthTex"), 4);
    glActiveTexture(GL_TEXTURE4);
    glBindTexture(GL_TEXTURE_2D, bufferDepthTex);

    glDisable(GL_CULL_FACE);
    quad->Draw();
}

void Renderer::DrawPostProcess() {
    glBindFramebuffer(GL_FRAMEBUFFER, processFBO);
    BindShader(blurShader);

    modelMatrix.ToIdentity();
    viewMatrix.ToIdentity();
    projMatrix.ToIdentity();
    UpdateShaderMatrices();

    glDisable(GL_DEPTH_TEST);
    glActiveTexture(GL_TEXTURE0);
    glUniform1i(glGetUniformLocation(blurShader->GetProgram(), "sceneTex"), 0);

    // Ping-pong between the two textures
    for (int i = 0; i < POST_PASSES; ++i) {
        // Horizontal pass
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, blurColourTex[1], 0);
        glUniform1i(glGetUniformLocation(blurShader->GetProgram(), "isVertical"), 0);
        glBindTexture(GL_TEXTURE_2D, blurColourTex[0]);
        quad->Draw();

        // Vertical pass
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, blurColourTex[0], 0);
        glUniform1i(glGetUniformLocation(blurShader->GetProgram(), "isVertical"), 1);
        glBindTexture(GL_TEXTURE_2D, blurColourTex[1]);
        quad->Draw();
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glEnable(GL_DEPTH_TEST);
}

void Renderer::PresentScene() {
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    BindShader(blurShader); // or a simple textured shader
    modelMatrix.ToIdentity();
    viewMatrix.ToIdentity();
    projMatrix.ToIdentity();
    UpdateShaderMatrices();

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, blurColourTex[0]);
    glUniform1i(glGetUniformLocation(blurShader->GetProgram(), "sceneTex"), 0);

    quad->Draw();
}

void Renderer::BlurControl(bool increase) {
    if (increase) {
        if (POST_PASSES <= 9) {
            POST_PASSES++;
        }
    }
    else {
        if (POST_PASSES >= 1) {
            POST_PASSES--;
        }
    }
}

void Renderer::TimeSkip(bool skip) {
    if (skip) {
        earthTex = SOIL_load_OGL_texture(
            TEXTUREDIR"GrassMud.JPG", SOIL_LOAD_AUTO,
            SOIL_CREATE_NEW_ID, SOIL_FLAG_MIPMAPS);

        earthBump = SOIL_load_OGL_texture(
            TEXTUREDIR"GrassMudNormal.JPG", SOIL_LOAD_AUTO,
            SOIL_CREATE_NEW_ID, SOIL_FLAG_MIPMAPS);

        castleTex = SOIL_load_OGL_texture(
            TEXTUREDIR_DC"py.jpg", SOIL_LOAD_AUTO,
            SOIL_CREATE_NEW_ID, SOIL_FLAG_MIPMAPS);

        castleBump = SOIL_load_OGL_texture(
            TEXTUREDIR"RockyNormal.JPG", SOIL_LOAD_AUTO,
            SOIL_CREATE_NEW_ID, SOIL_FLAG_MIPMAPS);

        // === CUBEMAP ADDITION ===
        cubeMap = SOIL_load_OGL_cubemap(
            TEXTUREDIR_DC"ny.jpg", TEXTUREDIR_DC"nx.jpg",
            TEXTUREDIR_DC"px.jpg", TEXTUREDIR_DC"nz.jpg",
            TEXTUREDIR_DC"py.jpg", TEXTUREDIR_DC"pz.jpg",
            SOIL_LOAD_RGB, SOIL_CREATE_NEW_ID, 0);
    }
    else {
        earthTex = SOIL_load_OGL_texture(
            TEXTUREDIR"GrassMudNormal.JPG", SOIL_LOAD_AUTO,
            SOIL_CREATE_NEW_ID, SOIL_FLAG_MIPMAPS);

        earthBump = SOIL_load_OGL_texture(
            TEXTUREDIR"GrassMudNormal.JPG", SOIL_LOAD_AUTO,
            SOIL_CREATE_NEW_ID, SOIL_FLAG_MIPMAPS);

        castleTex = SOIL_load_OGL_texture(
            TEXTUREDIR"GrassMudNormal.JPG", SOIL_LOAD_AUTO,
            SOIL_CREATE_NEW_ID, SOIL_FLAG_MIPMAPS);

        castleBump = SOIL_load_OGL_texture(
            TEXTUREDIR"RockyNormal.JPG", SOIL_LOAD_AUTO,
            SOIL_CREATE_NEW_ID, SOIL_FLAG_MIPMAPS);

        // === CUBEMAP ADDITION ===
        cubeMap = SOIL_load_OGL_cubemap(
            TEXTUREDIR"rusted_west.jpg", TEXTUREDIR"rusted_east.jpg",
            TEXTUREDIR"rusted_up.jpg", TEXTUREDIR"rusted_down.jpg",
            TEXTUREDIR"rusted_south.jpg", TEXTUREDIR"rusted_north.jpg",
            SOIL_LOAD_RGB, SOIL_CREATE_NEW_ID, 0);
    }
}