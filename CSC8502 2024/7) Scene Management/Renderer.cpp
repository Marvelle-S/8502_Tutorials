#include "Renderer.h"
#include "../nclgl/CubeRobot.h"
#include "../nclgl/Camera.h"
#include <algorithm>

Renderer::Renderer(Window& parent) : OGLRenderer(parent) {
    camera = new Camera(0.0f, 0.0f, Vector3(0, 100, 750.0f));
    quad = Mesh::GenerateQuad();
    cube = Mesh::LoadFromMeshFile("OffsetCubeY.msh");

    shader = new Shader("SceneVertex.glsl", "SceneFragment.glsl");

    texture = SOIL_load_OGL_texture(TEXTUREDIR "stainedglass.tga", SOIL_LOAD_AUTO, SOIL_CREATE_NEW_ID, 0);

    if (!shader->LoadSuccess() || !texture) {
        return;
    }

    root = new SceneNode();

    // add some transparent quads (stained glass panes)
    for (int i = 0; i < 5; ++i) {
        SceneNode* s = new SceneNode();
        s->SetColour(Vector4(1.0f, 1.0f, 1.0f, 0.5f)); // alpha < 1 => transparent
        s->SetTransform(Matrix4::Translation(Vector3(0, 100.0f, -300.0f + 100.0f + 100 * i)));
        s->SetModelScale(Vector3(100.0f, 100.0f, 100.0f));
        s->SetBoundingRadius(100.0f);
        s->SetMesh(quad);
        s->SetTexture(texture);
        root->AddChild(s);
    }

    root->AddChild(new CubeRobot(cube));

    projMatrix = Matrix4::Perspective(1.0f, 10000.0f, (float)width / (float)height, 45.0f);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    init = true;
}

Renderer::~Renderer(void) {
    delete root;
    delete quad;
    delete camera;
    delete cube;
    delete shader;
    glDeleteTextures(1, &texture);
}

void Renderer::UpdateScene(float dt) {
    camera->UpdateCamera(dt);
    viewMatrix = camera->BuildViewMatrix();
    // Build frustum from projection * view matrix
    frameFrustum.FromMatrix(projMatrix * viewMatrix);
    root->Update(dt);
}

void Renderer::BuildNodeLists(SceneNode* from) {
    if (frameFrustum.InsideFrustum(*from)) {
        Vector3 dir = from->GetWorldTransform().GetPositionVector() - camera->GetPosition();
        // store squared distance to camera (no sqrt required)
        from->SetCameraDistance(Vector3::Dot(dir, dir));

        if (from->GetColour().w < 1.0f) {
            transparentNodeList.push_back(from);
        }
        else {
            nodeList.push_back(from);
        }
    }

    for (vector<SceneNode*>::const_iterator i = from->GetChildIteratorStart(); i != from->GetChildIteratorEnd(); ++i) {
        BuildNodeLists(*i);
    }
}

void Renderer::SortNodeLists() {
    std::sort(transparentNodeList.rbegin(), transparentNodeList.rend(), SceneNode::CompareByCameraDistance);
    std::sort(nodeList.begin(), nodeList.end(), SceneNode::CompareByCameraDistance);
}

void Renderer::ClearNodeLists() {
    transparentNodeList.clear();
    nodeList.clear();
}

void Renderer::DrawNodes() {
    for (const auto& i : nodeList)
        DrawNode(i);
    for (const auto& i : transparentNodeList)
        DrawNode(i);
}

void Renderer::DrawNode(SceneNode* n) {
    if (n->GetMesh()) {
        Matrix4 model = n->GetWorldTransform() * Matrix4::Scale(n->GetModelScale());
        glUniformMatrix4fv(glGetUniformLocation(shader->GetProgram(), "modelMatrix"), 1, false, model.values);

        glUniform4fv(glGetUniformLocation(shader->GetProgram(), "nodeColour"), 1, (float*)&n->GetColour());

        GLuint nodeTex = n->GetTexture();
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, nodeTex);

        glUniform1i(glGetUniformLocation(shader->GetProgram(), "useTexture"), nodeTex ? 1 : 0);

        // let the node draw itself (bind VBO/VAO and draw)
        n->Draw(*this);
    }
}

void Renderer::RenderScene() {
    BuildNodeLists(root);
    SortNodeLists();

    glClear(GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT);

    BindShader(shader);
    UpdateShaderMatrices();

    glUniform1i(glGetUniformLocation(shader->GetProgram(), "diffuseTex"), 0);
    DrawNodes();

    ClearNodeLists();
}
