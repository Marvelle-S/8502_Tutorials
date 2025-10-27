#include "Frustum.h"
#include "SceneNode.h"
#include "Matrix4.h" // should expose mat.values[16] in column-major or row-major consistent with Matrix4

void Frustum::FromMatrix(const Matrix4& mat) {
    // The tutorial uses a matrix layout where values[] are:
    // values[0], values[4], values[8], values[12]  -> first column (x axis)
    // values[1], values[5], values[9], values[13]  -> second column (y axis)
    // values[2], values[6], values[10], values[14] -> third column (z axis)
    // values[3], values[7], values[11], values[15] -> fourth column (w axis)
    // If your Matrix4 uses a different layout, swap indices accordingly.
    Vector3 xaxis = Vector3(mat.values[0], mat.values[4], mat.values[8]);
    Vector3 yaxis = Vector3(mat.values[1], mat.values[5], mat.values[9]);
    Vector3 zaxis = Vector3(mat.values[2], mat.values[6], mat.values[10]);
    Vector3 waxis = Vector3(mat.values[3], mat.values[7], mat.values[11]);

    // RIGHT
    planes[0] = Plane(waxis - xaxis, (mat.values[15] - mat.values[12]), true);
    // LEFT
    planes[1] = Plane(waxis + xaxis, (mat.values[15] + mat.values[12]), true);
    // BOTTOM
    planes[2] = Plane(waxis + yaxis, (mat.values[15] + mat.values[13]), true);
    // TOP
    planes[3] = Plane(waxis - yaxis, (mat.values[15] - mat.values[13]), true);
    // NEAR
    planes[4] = Plane(waxis + zaxis, (mat.values[15] + mat.values[14]), true);
    // FAR
    planes[5] = Plane(waxis - zaxis, (mat.values[15] - mat.values[14]), true);
}

#include <vector>
bool Frustum::InsideFrustum(SceneNode& n) {
    for (int p = 0; p < 6; ++p) {
        if (!planes[p].SphereInPlane(n.GetWorldTransform().GetPositionVector(), n.GetBoundingRadius())) {
            return false; // outside this plane
        }
    }
    return true; // inside all planes (or intersecting)
}
