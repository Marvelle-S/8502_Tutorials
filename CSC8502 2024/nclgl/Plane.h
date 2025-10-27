#pragma once
#include "Vector3.h"

class Plane {
public:
    Plane(void) {};
    Plane(const Vector3& normal, float distance, bool normalise = false);
    ~Plane(void) {};

    void SetNormal(const Vector3& normal) { this->normal = normal; }
    Vector3 GetNormal() const { return normal; }

    void SetDistance(float dist) { distance = dist; }
    float GetDistance() const { return distance; }

    // returns true if a sphere at 'position' with 'radius' is at least partially in front of the plane
    bool SphereInPlane(const Vector3& position, float radius) const;

protected:
    Vector3 normal;
    float distance;
};
