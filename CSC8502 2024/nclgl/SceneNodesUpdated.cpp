#include "SceneNodeUpdated.h"

SceneNodeUpdated::SceneNodeUpdated(Mesh* mesh,GLuint texture ,GLuint bumpTexture) {
    this->mesh = mesh;
    this->texture = texture;
    this->bumpTexture = bumpTexture;
    parent = NULL;
    modelScale = Vector3(1, 1, 1);
    boundingRadius = 1.0f;
    distanceFromCamera = 0.0f;
    /*texture = 0;*/
}

SceneNodeUpdated::~SceneNodeUpdated(void) {
    for (unsigned int i = 0; i < children.size(); ++i) {
        delete children[i];
    }
}

void SceneNodeUpdated::AddChild(SceneNodeUpdated* s) {
    children.push_back(s);
    s->parent = this;
}

void SceneNodeUpdated::Draw(const OGLRenderer& r) {
    if (mesh) {
        mesh->Draw();
    }
}

void SceneNodeUpdated::Update(float dt) {
    if (parent) {
        worldTransform = parent->worldTransform * transform;
    }
    else {
        worldTransform = transform;
    }

    for (std::vector<SceneNodeUpdated*>::iterator i = children.begin();
        i != children.end(); ++i) {
        (*i)->Update(dt);
    }
}