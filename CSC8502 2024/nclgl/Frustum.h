#pragma once
#include "Plane.h"
class SceneNode; // forward
class Matrix4;

class Frustum {
public:
    Frustum(void) {};
    ~Frustum(void) {};

    // Fill planes from the combined projection * view matrix (mvp)
    void FromMatrix(const Matrix4& mvp);

    // Test whether SceneNode (assumed to have world position + bounding radius) is inside frustum
    bool InsideFrustum(SceneNode& n);

protected:
    Plane planes[6]; // 0: right, 1: left, 2: bottom, 3: top, 4: near, 5: far
};
