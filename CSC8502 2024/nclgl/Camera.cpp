#include "Camera.h"
#include "Window.h"
#include <algorithm>

void Camera::UpdateCamera(float dt) {
    // Mouse look
    pitch -= (Window::GetMouse()->GetRelativePosition().y);
    yaw -= (Window::GetMouse()->GetRelativePosition().x);

    // Clamp pitch to [-90, 90]
    pitch = std::min(pitch, 90.0f);
    pitch = std::max(pitch, -90.0f);

    // Wrap yaw to [0, 360]
    if (yaw < 0) yaw += 360.0f;
    if (yaw > 360.0f) yaw -= 360.0f;

    // Movement speed (30 units/sec)
    float speed = 30.0f * dt * 12.0;

    Matrix4 rotation = Matrix4::Rotation(yaw, Vector3(0, 1, 0));

    Vector3 forward = rotation * Vector3(0, 0, -1);
    Vector3 right = rotation * Vector3(1, 0, 0);

    if (freeMove) {
        // Keyboard movement
        if (Window::GetKeyboard()->KeyDown(KEYBOARD_W)) {
            position += forward * speed;
        }
        if (Window::GetKeyboard()->KeyDown(KEYBOARD_S)) {
            position -= forward * speed;
        }
        if (Window::GetKeyboard()->KeyDown(KEYBOARD_A)) {
            position -= right * speed;
        }
        if (Window::GetKeyboard()->KeyDown(KEYBOARD_D)) {
            position += right * speed;
        }
        if (Window::GetKeyboard()->KeyDown(KEYBOARD_SHIFT)) {
            position.y += speed;
        }
        if (Window::GetKeyboard()->KeyDown(KEYBOARD_SPACE)) {
            position.y -= speed;
        }
    }
    else {
        position += forward * speed;
        position -= right * speed;
    }

    

    // Freemove Toggle
    if (Window::GetKeyboard()->KeyTriggered(KEYBOARD_1)) {
        if (freeMove) freeMove = false;
        else freeMove = true;
    }
}

Matrix4 Camera::BuildViewMatrix() {
    // View matrix is the inverse of camera transform
    return Matrix4::Rotation(-pitch, Vector3(1, 0, 0)) *
        Matrix4::Rotation(-yaw, Vector3(0, 1, 0)) *
        Matrix4::Translation(-position);
}
