#pragma once
#include "Matrix4.h"
#include "Vector3.h"
#include <vector>

class Camera {
public:
    struct CameraKeyframe {
        Vector3 position;
        float pitch;
        float yaw;

        CameraKeyframe(Vector3 pos, float p, float y)
            : position(pos), pitch(p), yaw(y) {
        }
    };

    Camera(void) {
        yaw = 0.0f;
        pitch = 0.0f;
    }

    Camera(float pitch, float yaw, Vector3 position) {
        this->pitch = pitch;
        this->yaw = yaw;
        this->position = position;
    }

    ~Camera(void) {};

    void UpdateCamera(float dt = 1.0f);
    Matrix4 BuildViewMatrix();

    Vector3 GetPosition() const { return position; }
    void SetPosition(Vector3 val) { position = val; }

    float GetYaw() const { return yaw; }
    void SetYaw(float y) { yaw = y; }

    float GetPitch() const { return pitch; }
    void SetPitch(float p) { pitch = p; }

    void PrintCameraPosition();
    void SetTrackPoints(const std::vector<CameraKeyframe>& points);
    void SetTrackSpeed(float speed) { trackSpeed = speed; }
    
	bool blurring = false;
    bool IsBlurring() const { return blurring; }
    bool deblurring = false;
    void SetDeblurring() { deblurring = !deblurring; }
    bool timeFlip = false;
    bool ShouldTimeFlip() const { return timeFlip; }
    void ResetTimeFlip() { timeFlip = false; }

protected:
    std::vector<CameraKeyframe> trackPoints;
    int currentTrackIndex = 0;
    float trackProgress = 0.0f;
    float trackSpeed = 10.0f;

    float yaw;
    float pitch;
    bool freeMove = false;
    Vector3 position; // Defaults to (0,0,0)
};