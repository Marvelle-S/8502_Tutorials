#pragma once

#include "OGLRenderer.h"
#include "Matrix4.h"
#include "Vector3.h"
#include "Vector4.h"
#include "Mesh.h"
#include <vector>

class SceneNodeUpdated {
public:
    SceneNodeUpdated(Mesh* mesh = NULL, GLuint texture = NULL, GLuint bumpTexture = NULL);
    ~SceneNodeUpdated(void);

    void SetTransform(const Matrix4& matrix) { transform = matrix; }
    const Matrix4& GetTransform() const { return transform; }
    Matrix4 GetWorldTransform() const { return worldTransform; }

    Vector4 GetColour() const { return colour; }
    void SetColour(Vector4 c) { colour = c; }

    Vector3 GetModelScale() const { return modelScale; }
    void SetModelScale(Vector3 s) { modelScale = s; }

    Mesh* GetMesh() const { return mesh; }
    void SetMesh(Mesh* m) { mesh = m; }

    void AddChild(SceneNodeUpdated* s);

    void Update(float dt);
    void Draw(const OGLRenderer& r);

    // Texture support - diffuse and bump
    void SetTexture(GLuint tex) { texture = tex; }
    void SetBumpTexture(GLuint bump) { bumpTexture = bump; }
    GLuint GetTexture() const { return texture; }
    GLuint GetBumpTexture() const { return bumpTexture; }

    // Iterator support for children
    std::vector<SceneNodeUpdated*>::const_iterator GetChildIteratorStart() const {
        return children.begin();
    }
    std::vector<SceneNodeUpdated*>::const_iterator GetChildIteratorEnd() const {
        return children.end();
    }

    float GetBoundingRadius() const { return boundingRadius; }
    void SetBoundingRadius(float f) { boundingRadius = f; }

    float GetCameraDistance() const { return distanceFromCamera; }
    void SetCameraDistance(float f) { distanceFromCamera = f; }

    static bool CompareByCameraDistance(SceneNodeUpdated* a, SceneNodeUpdated* b) {
        return (a->distanceFromCamera < b->distanceFromCamera) ? true : false;
    }

protected:
    SceneNodeUpdated* parent;
    Mesh* mesh;
    Matrix4 worldTransform;
    Matrix4 transform;
    Vector3 modelScale;
    Vector4 colour;
    std::vector<SceneNodeUpdated*> children;

    float distanceFromCamera;
    float boundingRadius;

    // Texture handles
    GLuint texture;      // Diffuse texture
    GLuint bumpTexture;  // Normal/bump map texture
};