#include "Camera.h"
#include "Window.h"
#include <algorithm>
#include <vector>
#include <iostream>

// Add these to your Camera class header:
// struct CameraKeyframe {
//     Vector3 position;
//     float pitch;
//     float yaw;
// };
// std::vector<CameraKeyframe> trackPoints;
// int currentTrackIndex = 0;
// float trackProgress = 0.0f;
// float trackSpeed = 10.0f;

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
    float speed = 30.0f * dt * 24.0;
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
        // Track-based camera movement with interpolation
        if (trackPoints.size() >= 2) {
            // Get current segment
            CameraKeyframe start = trackPoints[currentTrackIndex];
            CameraKeyframe end = trackPoints[(currentTrackIndex + 1) % trackPoints.size()];

            // Calculate segment length
            Vector3 segment = end.position - start.position;
            float segmentLength = segment.Length();

            // Update progress along segment
            trackProgress += (trackSpeed * dt) / segmentLength;

            // Check if we've reached the next point
            if (trackProgress >= 1.0f) {
                trackProgress = 0.0f;
                currentTrackIndex = (currentTrackIndex + 1) % trackPoints.size();

                // Update for new segment
                start = trackPoints[currentTrackIndex];
                end = trackPoints[(currentTrackIndex + 1) % trackPoints.size()];
            }

            // Interpolate position
            position = start.position + (end.position - start.position) * trackProgress;

            // Interpolate rotation
            // Handle yaw wrapping for shortest path
            float yawDiff = end.yaw - start.yaw;
            if (yawDiff > 180.0f) yawDiff -= 360.0f;
            if (yawDiff < -180.0f) yawDiff += 360.0f;

            pitch = start.pitch + (end.pitch - start.pitch) * trackProgress;
            yaw = start.yaw + yawDiff * trackProgress;

            // Wrap yaw to [0, 360]
            if (yaw < 0) yaw += 360.0f;
            if (yaw > 360.0f) yaw -= 360.0f;

            // Optional: Smooth interpolation (Smoothstep)
             float t = trackProgress * trackProgress * (3.0f - 2.0f * trackProgress);
             position = start.position + (end.position - start.position) * t;
             pitch = start.pitch + (end.pitch - start.pitch) * t;
             yaw = start.yaw + yawDiff * t;
        }
    }

    // Freemove Toggle
    if (Window::GetKeyboard()->KeyTriggered(KEYBOARD_1)) {
        freeMove = !freeMove;
    }

    // Print camera position and rotation (triggered by P key)
    if (Window::GetKeyboard()->KeyTriggered(KEYBOARD_P)) {
        PrintCameraPosition();
    }
}

void Camera::PrintCameraPosition() {
    std::cout << "Camera Position: ("
        << position.x << ", "
        << position.y << ", "
        << position.z << ")" << std::endl;
    std::cout << "Camera Rotation: Pitch=" << pitch
        << ", Yaw=" << yaw << std::endl;
    std::cout << "Complete Keyframe: {Vector3("
        << position.x << ", "
        << position.y << ", "
        << position.z << "), "
        << pitch << ", "
        << yaw << "}" << std::endl;
    std::cout << "---" << std::endl;
}


void Camera::SetTrackPoints(const std::vector<CameraKeyframe>& points) {
    trackPoints = points;
    currentTrackIndex = 0;
    trackProgress = 0.0f;
    if (!points.empty()) {
        position = points[0].position;
        pitch = points[0].pitch;
        yaw = points[0].yaw;
    }
}

Matrix4 Camera::BuildViewMatrix() {
    return Matrix4::Rotation(-pitch, Vector3(1, 0, 0)) *
        Matrix4::Rotation(-yaw, Vector3(0, 1, 0)) *
        Matrix4::Translation(-position);
}