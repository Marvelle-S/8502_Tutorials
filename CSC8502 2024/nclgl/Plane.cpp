#include "Plane.h"
#include <cmath>
#include "Vector3.h"

Plane::Plane(const Vector3& normal, float distance, bool normalise) {
    if (normalise) {
        float length = sqrtf(Vector3::Dot(normal, normal));

        this->normal = normal;
        this->distance = distance;

    }
    else {
        this->normal = normal;
        this->distance = distance;
    }
}

bool Plane::SphereInPlane(const Vector3& position, float radius) const {
    if (Vector3::Dot(position, normal) + distance <= -radius) {
        return false;
    }
    return true;
}
