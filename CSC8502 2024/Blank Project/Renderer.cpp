#include "Renderer.h"
#include "../nclgl/HeightMap.h"
#include "../nclgl/Camera.h"
#include "../nclgl/Light.h"
#include "../nclgl/MeshAnimation.h"
#include "../nclgl/MeshMaterial.h"


Renderer::Renderer(Window& parent) : OGLRenderer(parent) {
    sphere = Mesh::LoadFromMeshFile("Sphere.msh");
    castle = Mesh::LoadFromMeshFile("Castle.msh");
    if (!castle) return;
    

    quad = Mesh::GenerateQuad();
    heightMap = new HeightMap(TEXTUREDIR"NoiseUpdated.png");
    rainTexture = 0;

    SetStartTexture();

    Vector3 heightmapSize = heightMap->GetHeightmapSize();

    // SCENE GRAPH SETUP
    root = new SceneNodeUpdated();  // Create root node

    // Load bird mesh and animation
    birdMesh = Mesh::LoadFromMeshFile("Bird.msh");
    birdAnim = new MeshAnimation("Bird.anm");
    birdMaterial = new MeshMaterial("Bird.mat");

    if (birdMesh && birdAnim && birdMaterial) {
        // Load bird textures (using castle texture as placeholder for now)
        // Load bird textures from material file
        for (int i = 0; i < birdMesh->GetSubMeshCount(); ++i) {
            const MeshMaterialEntry* matEntry = birdMaterial->GetMaterialForLayer(i);
            if (!matEntry) {
                std::cerr << "Warning: No material entry for bird submesh " << i << std::endl;
                birdTextures.emplace_back(0); // Push placeholder
                continue;
            }

            const std::string* filename = nullptr;
            matEntry->GetEntry("Diffuse", &filename);
            if (!filename) {
                std::cerr << "Warning: No diffuse texture for bird submesh " << i << std::endl;
                birdTextures.emplace_back(0);
                continue;
            }

            std::string path = TEXTUREDIR + *filename;
            GLuint texID = SOIL_load_OGL_texture(path.c_str(),
                SOIL_LOAD_AUTO, SOIL_CREATE_NEW_ID,
                SOIL_FLAG_MIPMAPS | SOIL_FLAG_INVERT_Y);

            if (!texID) {
                std::cerr << "Failed to load bird texture: " << path << std::endl;
            }

            birdTextures.emplace_back(texID);
        }

        birdCurrentFrame = 0;
        birdFrameTime = 0.0f;

        // Center on castle instead of heightmap center
        Vector3 castlePos = heightmapSize * Vector3(0.6f, 0.9f, 0.55f);

        for (int i = 0; i < 3; ++i) {
            Bird bird;
            bird.angle = (i * 120.0f) * (PI / 180.0f);
            bird.height = 1400.0f + (i * 50.0f); // Relative to castle
            bird.radius = 1500.0f; // Smaller radius around castle
            bird.speed = 0.3f + (i * 0.15f);

            // DON'T create a scene node - just store the transform
            bird.node = nullptr; // We don't need this anymore

            // Calculate initial position
            bird.position = castlePos + Vector3(
                bird.radius * cos(bird.angle),
                bird.height,
                bird.radius * sin(bird.angle)
            );

            birds.push_back(bird);
        }

        std::cout << "Bird mesh loaded: YES" << std::endl;
        std::cout << "Bird joint count: " << birdMesh->GetJointCount() << std::endl;
        std::cout << "Number of birds created: " << birds.size() << std::endl;
        std::cout << "Castle position: " << castlePos.x << ", " << castlePos.y << ", " << castlePos.z << std::endl;
        for (size_t i = 0; i < birds.size(); i++) {
            std::cout << "Bird " << i << " initial position: "
                << birds[i].position.x << ", "
                << birds[i].position.y << ", "
                << birds[i].position.z << std::endl;
        }
    }


    SceneNodeUpdated* terrainNode = new SceneNodeUpdated(heightMap, earthTex, earthBump);
    terrainNode->SetTransform(Matrix4::Translation(Vector3(0, 0, 0)));
    root->AddChild(terrainNode);

    // Castle node with textures
    SceneNodeUpdated* castleNode = new SceneNodeUpdated(castle, castleTex, castleBump);
    castleNode->SetTransform(Matrix4::Translation(heightmapSize * Vector3(0.6f, 0.9f, 0.55f)));
    castleNode->SetModelScale(Vector3(30.0f, 30.0f, 30.0f));
    root->AddChild(castleNode);

    camera = new Camera(-45.0f, 0.0f, heightmapSize * Vector3(0.5f, 5.0f, 0.5f));
    camera2 = new Camera(-45.0f, 180.0f, heightmapSize * Vector3(0.5f, 5.0f, 0.5f));
    splitScreenEnabled = false;
    activeCamera = 0;
    independentCameraControl = true;

    //std::vector<Camera::CameraKeyframe> cameraTrackA = {
    //Camera::CameraKeyframe(Vector3(0, 10, 0), 0.0f, 0.0f),      // forward
    //Camera::CameraKeyframe(Vector3(50, 15, 50), -10.0f, 45.0f), // downright
    //Camera::CameraKeyframe(Vector3(100, 10, 0), 5.0f, 90.0f),   // slightly up-right
    //Camera::CameraKeyframe(Vector3(50, 5, -50), 0.0f, 180.0f)   // back
    //};
    std::vector<Camera::CameraKeyframe> cameraTrackB = {
        Camera::CameraKeyframe(Vector3(-322.442, 920.687, 4471.43), 5.96986f, 283.631f),
        Camera::CameraKeyframe(Vector3(2843, 3167.5, 712.025), -33.0126f, 200.95f),
        Camera::CameraKeyframe(Vector3(8370.58f, 1450.68f, 2067.68f), -9.38f, 115.21f),
        Camera::CameraKeyframe(Vector3(7233.86f, 1450.68f, 7867.57f), -10.85f, 36.74f)
    };
    camera->SetTrackSpeed(500.0f);
    camera->SetTrackPoints(cameraTrackB);
    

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

    // Initialize fog
    fogEnabled = false;
    fogColor = Vector4(0.7f, 0.7f, 0.8f, 1.0f); // Grayish fog
    fogDensity = 0.0005f;
    fogStart = 1000.0f;
    fogEnd = 5000.0f;

    // Initialize rain
    rainEnabled = false;
    rainShader = new Shader("rainVertex.glsl", "rainFragment.glsl");

    if (rainShader->LoadSuccess()) {
        rainParticles = Mesh::GenerateQuad();

        // Create a rain streak texture (vertical line)
        const int texWidth = 4;
        const int texHeight = 16;
        unsigned char rainTexData[texWidth * texHeight * 4];

        for (int y = 0; y < texHeight; y++) {
            for (int x = 0; x < texWidth; x++) {
                int index = (y * texWidth + x) * 4;

                // Create a vertical gradient that's brighter in the middle
                float horizontalFade = 1.0f - abs(x - texWidth / 2.0f) / (texWidth / 2.0f);
                float verticalFade = 1.0f - (float)y / texHeight; // Fade towards bottom
                float alpha = horizontalFade * verticalFade * 255.0f;

                rainTexData[index + 0] = 255; // R
                rainTexData[index + 1] = 255; // G
                rainTexData[index + 2] = 255; // B
                rainTexData[index + 3] = (unsigned char)alpha; // A
            }
        }

        glGenTextures(1, &rainTexture);
        glBindTexture(GL_TEXTURE_2D, rainTexture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, texWidth, texHeight, 0,
            GL_RGBA, GL_UNSIGNED_BYTE, rainTexData);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

        // Initialize rain drops
        Vector3 heightmapSize = heightMap->GetHeightmapSize();
        rainDrops.reserve(MAX_RAIN_DROPS);

        for (int i = 0; i < MAX_RAIN_DROPS; ++i) {
            RainDrop drop;
            drop.position = Vector3(
                (float)(rand() % (int)heightmapSize.x),
                (float)(rand() % 2000 + 1000),
                (float)(rand() % (int)heightmapSize.z)
            );
            drop.velocity = 500.0f + (float)(rand() % 200);
            drop.lifetime = (float)(rand() % 100) / 100.0f;
            rainDrops.push_back(drop);
        }
    }

    sceneShader = new Shader("BumpVertex.glsl", "bufferFragment.glsl");
    pointlightShader = new Shader("pointlightvert.glsl", "pointlightfrag.glsl");
    combineShader = new Shader("combinevert.glsl", "combineFragPlus.glsl");
    skyboxShader = new Shader("skyboxVertex.glsl", "skyboxFragment.glsl");
    blurShader = new Shader("TexturedVertex.glsl", "processfrag.glsl");
    birdShader = new Shader("SkinningVertex.glsl", "SkinningFragment.glsl");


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

    GenerateScreenTexture(bufferDepthTex, true);
    GenerateScreenTexture(bufferColourTex);
    GenerateScreenTexture(bufferNormalTex);
    GenerateScreenTexture(lightDiffuseTex);
    GenerateScreenTexture(lightSpecularTex);
    GenerateScreenTexture(skyboxTex);

    glGenFramebuffers(1, &skyboxFBO);
    glBindFramebuffer(GL_FRAMEBUFFER, skyboxFBO);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, skyboxTex, 0);
    GLenum skyboxBuffers[1] = { GL_COLOR_ATTACHMENT0 };
    glDrawBuffers(1, skyboxBuffers);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        return;
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);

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

   
    GenerateScreenTexture(combinedTex);

    glGenFramebuffers(1, &combinedFBO);
    glBindFramebuffer(GL_FRAMEBUFFER, combinedFBO);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, combinedTex, 0);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "Failed to create combinedFBO!\n";
        return;
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);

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
    delete blurShader;
    delete camera2;

    delete root; 

    delete camera;
    delete sphere;
    delete quad;
    delete[] pointLights;

    delete birdMesh;
    delete birdAnim;
    delete birdMaterial;
    delete birdShader;


    delete rainShader;
    delete rainParticles;
    if (rainTexture != 0) {
        glDeleteTextures(1, &rainTexture);
    }

    glDeleteFramebuffers(1, &processFBO);
    glDeleteTextures(2, blurColourTex);

    glDeleteTextures(1, &bufferColourTex);
    glDeleteTextures(1, &bufferNormalTex);
    glDeleteTextures(1, &bufferDepthTex);
    glDeleteTextures(1, &lightDiffuseTex);
    glDeleteTextures(1, &lightSpecularTex);
    glDeleteTextures(1, &skyboxTex);

    glDeleteFramebuffers(1, &bufferFBO);
    glDeleteFramebuffers(1, &pointLightFBO);
    glDeleteFramebuffers(1, &skyboxFBO);

    glDeleteTextures(1, &combinedTex);
    glDeleteFramebuffers(1, &combinedFBO);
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
    if (independentCameraControl) {
        GetActiveCamera()->UpdateCamera(dt);
    }
    else {
        camera->UpdateCamera(dt);
        camera2->UpdateCamera(dt);
    }
    root->Update(dt);

    if (birdAnim) {
        birdFrameTime -= dt;
        while (birdFrameTime < 0.0f) {
            birdCurrentFrame = (birdCurrentFrame + 1) % birdAnim->GetFrameCount();
            birdFrameTime += 1.0f / birdAnim->GetFrameRate();
        }

        Vector3 heightmapSize = heightMap->GetHeightmapSize();
        Vector3 castlePos = heightmapSize * Vector3(0.6f, 0.9f, 0.55f);

        for (auto& bird : birds) {
            bird.angle += bird.speed * dt;

            // Update position directly
            bird.position = castlePos + Vector3(
                bird.radius * cos(bird.angle),
                bird.height,
                bird.radius * sin(bird.angle)
            );
        }
    }


    
    // Update rain
    if (rainEnabled) {
        UpdateRain(dt);
    }
}

void Renderer::RenderScene() {
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    if (splitScreenEnabled) {
        int halfHeight = height / 2;

        // Top viewport
        Camera* tempCamera = camera;
        camera = camera;
        projMatrix = Matrix4::Perspective(1.0f, 100000.0f, (float)width / (float)halfHeight, 45.0f);
        glViewport(0, 0, width, height);

        DrawSkybox();
        FillBuffers();
        DrawPointLights();
        CombineBuffers();

        if (rainEnabled) {
            glBindFramebuffer(GL_FRAMEBUFFER, combinedFBO);
            DrawRain();
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
        }

        // ADD BLUR HERE if POST_PASSES > 0
        if (POST_PASSES > 0) {
            glBindFramebuffer(GL_READ_FRAMEBUFFER, combinedFBO);
            glBindFramebuffer(GL_DRAW_FRAMEBUFFER, processFBO);
            glBlitFramebuffer(0, 0, width, height, 0, 0, width, height,
                GL_COLOR_BUFFER_BIT, GL_NEAREST);
            DrawPostProcess();

            glBindFramebuffer(GL_READ_FRAMEBUFFER, processFBO);
            glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
            glBlitFramebuffer(0, 0, width, height,
                0, halfHeight, width, height,
                GL_COLOR_BUFFER_BIT, GL_LINEAR);
        }
        else {
            glBindFramebuffer(GL_READ_FRAMEBUFFER, combinedFBO);
            glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
            glBlitFramebuffer(0, 0, width, height,
                0, halfHeight, width, height,
                GL_COLOR_BUFFER_BIT, GL_LINEAR);
        }

        // Bottom viewport - same changes
        camera = camera2;
        projMatrix = Matrix4::Perspective(1.0f, 100000.0f, (float)width / (float)halfHeight, 45.0f);
        glViewport(0, 0, width, height);

        DrawSkybox();
        FillBuffers();
        DrawPointLights();
        CombineBuffers();

        if (rainEnabled) {
            glBindFramebuffer(GL_FRAMEBUFFER, combinedFBO);
            DrawRain();
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
        }

        if (POST_PASSES > 0) {
            glBindFramebuffer(GL_READ_FRAMEBUFFER, combinedFBO);
            glBindFramebuffer(GL_DRAW_FRAMEBUFFER, processFBO);
            glBlitFramebuffer(0, 0, width, height, 0, 0, width, height,
                GL_COLOR_BUFFER_BIT, GL_NEAREST);
            DrawPostProcess();

            glBindFramebuffer(GL_READ_FRAMEBUFFER, processFBO);
            glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
            glBlitFramebuffer(0, 0, width, height,
                0, 0, width, halfHeight,
                GL_COLOR_BUFFER_BIT, GL_LINEAR);
        }
        else {
            glBindFramebuffer(GL_READ_FRAMEBUFFER, combinedFBO);
            glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
            glBlitFramebuffer(0, 0, width, height,
                0, 0, width, halfHeight,
                GL_COLOR_BUFFER_BIT, GL_LINEAR);
        }

        camera = tempCamera;

        // Dividing line
        glDisable(GL_DEPTH_TEST);
        glEnable(GL_SCISSOR_TEST);
        glScissor(0, halfHeight - 2, width, 4);
        glClearColor(1.0f, 1.0f, 1.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        glDisable(GL_SCISSOR_TEST);
        glEnable(GL_DEPTH_TEST);
        glClearColor(0.2f, 0.2f, 0.2f, 1.0f);
    }
    else {
        // Single camera mode
        RenderViewport(camera, 0, 0, width, height);
    }
}

void Renderer::DrawSkybox() {
    glBindFramebuffer(GL_FRAMEBUFFER, skyboxFBO);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glDepthMask(GL_FALSE);
    BindShader(skyboxShader);

    viewMatrix = camera->BuildViewMatrix();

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

    // Set fog uniforms
    GLuint fogEnabledLoc = glGetUniformLocation(sceneShader->GetProgram(), "fogEnabled");
    GLuint fogColorLoc = glGetUniformLocation(sceneShader->GetProgram(), "fogColor");
    GLuint fogDensityLoc = glGetUniformLocation(sceneShader->GetProgram(), "fogDensity");
    GLuint fogStartLoc = glGetUniformLocation(sceneShader->GetProgram(), "fogStart");
    GLuint fogEndLoc = glGetUniformLocation(sceneShader->GetProgram(), "fogEnd");
    GLuint cameraPosLoc = glGetUniformLocation(sceneShader->GetProgram(), "cameraPos");

    if (fogEnabledLoc != -1) glUniform1i(fogEnabledLoc, fogEnabled);
    if (fogColorLoc != -1) glUniform4fv(fogColorLoc, 1, (float*)&fogColor);
    if (fogDensityLoc != -1) glUniform1f(fogDensityLoc, fogDensity);
    if (fogStartLoc != -1) glUniform1f(fogStartLoc, fogStart);
    if (fogEndLoc != -1) glUniform1f(fogEndLoc, fogEnd);
    if (cameraPosLoc != -1) {
        Vector3 camPos = camera->GetPosition();
        glUniform3fv(cameraPosLoc, 1, (float*)&camPos);
    }

    modelMatrix.ToIdentity();
    viewMatrix = camera->BuildViewMatrix();
    UpdateShaderMatrices();

    // Draw static scene nodes (terrain and castle)
    DrawNode(root);

    // Draw animated birds with skinning shader
    // Draw animated birds with skinning shader
    if (birdMesh && birdAnim && birdShader && birdShader->LoadSuccess()) {
        BindShader(birdShader);

        glUniform1i(glGetUniformLocation(birdShader->GetProgram(), "diffuseTex"), 0);

        std::vector<Matrix4> frameMatrices;
        const Matrix4* invBindPose = birdMesh->GetInverseBindPose();
        const Matrix4* frameData = birdAnim->GetJointData(birdCurrentFrame);

        for (unsigned int i = 0; i < birdMesh->GetJointCount(); ++i) {
            frameMatrices.emplace_back(frameData[i] * invBindPose[i]);
        }

        int j = glGetUniformLocation(birdShader->GetProgram(), "joints");
        glUniformMatrix4fv(j, frameMatrices.size(), false, (float*)frameMatrices.data());

        // Draw each bird
        for (const auto& bird : birds) {
            // Calculate rotation to face direction of movement
            float facing = bird.angle + (PI / 2.0f);

            // Create transform directly from position
            modelMatrix = Matrix4::Translation(bird.position) *
                Matrix4::Rotation(facing * (180.0f / PI), Vector3(0, 1, 0)) *
                Matrix4::Scale(Vector3(100.0f, 100.0f, 100.0f));

            UpdateShaderMatrices();

            // Draw each submesh with its corresponding texture
            for (int i = 0; i < birdMesh->GetSubMeshCount(); ++i) {
                glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_2D, birdTextures[i]);
                birdMesh->DrawSubMesh(i);
            }
        }
    }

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
    glBindFramebuffer(GL_FRAMEBUFFER, combinedFBO);  // Changed from 0
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);  // Clear the buffer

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
    glEnable(GL_CULL_FACE);  // Re-enable after drawing

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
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
            TEXTUREDIR_DC"Rocky.JPG", SOIL_LOAD_AUTO,
            SOIL_CREATE_NEW_ID, SOIL_FLAG_MIPMAPS);

        castleBump = SOIL_load_OGL_texture(
            TEXTUREDIR"RockyNormal.JPG", SOIL_LOAD_AUTO,
            SOIL_CREATE_NEW_ID, SOIL_FLAG_MIPMAPS);

        cubeMap = SOIL_load_OGL_cubemap(
            TEXTUREDIR_DC"px.jpg", TEXTUREDIR_DC"nx.jpg",
            TEXTUREDIR_DC"py.jpg", TEXTUREDIR_DC"ny.jpg",
            TEXTUREDIR_DC"pz.jpg", TEXTUREDIR_DC"nz.jpg",
            SOIL_LOAD_RGB, SOIL_CREATE_NEW_ID, 0);
    }
    else {
        SetStartTexture();
    }

    // Update scene node textures
    UpdateNodeTextures(root);
}

void Renderer::SetStartTexture() {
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
}

void Renderer::DrawNode(SceneNodeUpdated* n) {
    if (!n) return;

    if (n->GetMesh()) {
        // Bind this node's textures
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, n->GetTexture());

        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, n->GetBumpTexture());

        // Set model matrix with world transform and scale
        modelMatrix = n->GetWorldTransform() * Matrix4::Scale(n->GetModelScale());
        UpdateShaderMatrices();

        // Draw the mesh
        n->Draw(*this);
    }

    // Recursively draw all children
    for (std::vector<SceneNodeUpdated*>::const_iterator i = n->GetChildIteratorStart();
        i != n->GetChildIteratorEnd(); ++i) {
        DrawNode(*i); 
    }
}

void Renderer::UpdateNodeTextures(SceneNodeUpdated* node) {
    if (!node) return;

    // Update textures based on mesh type
    if (node->GetMesh() == heightMap) {
        node->SetTexture(earthTex);
        node->SetBumpTexture(earthBump);
    }
    else if (node->GetMesh() == castle) {
        node->SetTexture(castleTex);
        node->SetBumpTexture(castleBump);
    }

    // Recursively update children
    for (std::vector<SceneNodeUpdated*>::const_iterator i = node->GetChildIteratorStart();
        i != node->GetChildIteratorEnd(); ++i) {
        UpdateNodeTextures(*i);
    }
}

void Renderer::ToggleSplitScreen() {
    splitScreenEnabled = !splitScreenEnabled;
}

void Renderer::ToggleActiveCamera() {
    activeCamera = (activeCamera == 0) ? 1 : 0;
}

Camera* Renderer::GetActiveCamera() {
    return (activeCamera == 0) ? camera : camera2;
}

void Renderer::RenderViewport(Camera* cam, int x, int y, int w, int h) {
    Camera* originalCamera = camera;
    camera = cam;

    float aspectRatio = (float)w / (float)h;
    projMatrix = Matrix4::Perspective(1.0f, 100000.0f, aspectRatio, 45.0f);

    glViewport(0, 0, width, height);
    glDisable(GL_SCISSOR_TEST);

    // Render pipeline
    DrawSkybox();
    FillBuffers();
    DrawPointLights();
    CombineBuffers();

    // ADD RAIN RENDERING HERE
    if (rainEnabled) {
        glBindFramebuffer(GL_FRAMEBUFFER, combinedFBO);
        DrawRain();
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }

    // Apply blur post-processing if needed
    if (POST_PASSES > 0) {
        // Copy combined result to blur input
        glBindFramebuffer(GL_READ_FRAMEBUFFER, combinedFBO);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, processFBO);
        glBlitFramebuffer(0, 0, width, height, 0, 0, width, height,
            GL_COLOR_BUFFER_BIT, GL_NEAREST);

        // Apply blur
        DrawPostProcess();

        // Use blurred result for presentation
        glEnable(GL_SCISSOR_TEST);
        glScissor(x, y, w, h);
        glViewport(x, y, w, h);

        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        BindShader(blurShader);
        modelMatrix.ToIdentity();
        viewMatrix.ToIdentity();
        projMatrix.ToIdentity();
        UpdateShaderMatrices();

        glDisable(GL_DEPTH_TEST);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, blurColourTex[0]);
        glUniform1i(glGetUniformLocation(blurShader->GetProgram(), "sceneTex"), 0);
        quad->Draw();
        glEnable(GL_DEPTH_TEST);
    }
    else {
        // No blur - just present combined texture directly
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glEnable(GL_SCISSOR_TEST);
        glScissor(x, y, w, h);
        glViewport(x, y, w, h);

        BindShader(blurShader);
        modelMatrix.ToIdentity();
        viewMatrix.ToIdentity();
        projMatrix.ToIdentity();
        UpdateShaderMatrices();

        glDisable(GL_DEPTH_TEST);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, combinedTex);
        glUniform1i(glGetUniformLocation(blurShader->GetProgram(), "sceneTex"), 0);
        quad->Draw();
        glEnable(GL_DEPTH_TEST);
    }

    glDisable(GL_SCISSOR_TEST);
    camera = originalCamera;
}

void Renderer::ToggleFog() {
    fogEnabled = !fogEnabled;
}

void Renderer::ToggleRain() {
    rainEnabled = !rainEnabled;
}

void Renderer::UpdateRain(float dt) {
    Vector3 heightmapSize = heightMap->GetHeightmapSize();

    for (auto& drop : rainDrops) {
        // Update position
        drop.position.y -= drop.velocity * dt;
        drop.lifetime += dt;

        // Reset raindrop if it hits the ground or lives too long
        if (drop.position.y < 0.0f || drop.lifetime > 5.0f) {
            drop.position = Vector3(
                (float)(rand() % (int)heightmapSize.x),
                2000.0f + (float)(rand() % 500),
                (float)(rand() % (int)heightmapSize.z)
            );
            drop.velocity = 500.0f + (float)(rand() % 200);
            drop.lifetime = 0.0f;
        }
    }
}

void Renderer::DrawRain() {
    if (!rainEnabled) {
        std::cout << "Rain disabled\n";
        return;
    }

    if (!rainShader->LoadSuccess()) {
        std::cout << "Rain shader failed to load\n";
        return;
    }

    std::cout << "Drawing " << rainDrops.size() << " raindrops\n";

    if (!rainEnabled || !rainShader->LoadSuccess()) return;

    BindShader(rainShader);

    // Set up rain rendering state
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glDisable(GL_CULL_FACE);

    // Bind rain texture
    glUniform1i(glGetUniformLocation(rainShader->GetProgram(), "diffuseTex"), 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, rainTexture);

    // Set rain color (light blue-white with transparency)
    Vector4 rainColor = Vector4(0.9f, 0.95f, 1.0f, 0.4f);
    glUniform4fv(glGetUniformLocation(rainShader->GetProgram(), "rainColor"), 1, (float*)&rainColor);

    // Update shader matrices for rain
    viewMatrix = camera->BuildViewMatrix();
    UpdateShaderMatrices();

    // Draw each raindrop
    for (const auto& drop : rainDrops) {
        // Simple translation matrix with elongated scale for rain streaks
        modelMatrix = Matrix4::Translation(drop.position) *
            Matrix4::Scale(Vector3(1.5f, 25.0f, 1.5f)); // Tall and thin for rain effect

        UpdateShaderMatrices();
        rainParticles->Draw();
    }

    // Restore rendering state
    glDepthMask(GL_TRUE);
    glEnable(GL_CULL_FACE);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}