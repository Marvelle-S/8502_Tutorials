#include "Camera.h"
#include "Window.h"
#include <algorithm>
#include <vector>
#include <iostream>


void Camera::UpdateCamera(float dt) {
        pitch -= (Window::GetMouse()->GetRelativePosition().y);
    yaw -= (Window::GetMouse()->GetRelativePosition().x);
        pitch = std::min(pitch, 90.0f);
    pitch = std::max(pitch, -90.0f);
        if (yaw < 0) yaw += 360.0f;
    if (yaw > 360.0f) yaw -= 360.0f;
        float speed = 30.0f * dt * 24.0;

    Matrix4 rotation = Matrix4::Rotation(yaw, Vector3(0, 1, 0));
    Vector3 forward = rotation * Vector3(0, 0, -1);
    Vector3 right = rotation * Vector3(1, 0, 0);

    if (freeMove) {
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
        if (trackPoints.size() >= 2) {
            CameraKeyframe start = trackPoints[currentTrackIndex];
            CameraKeyframe end = trackPoints[(currentTrackIndex + 1) % trackPoints.size()];

            Vector3 segment = end.position - start.position;
            float segmentLength = segment.Length();

            trackProgress += (trackSpeed * 2 * dt) / segmentLength;

            // Check if we're on the last segment (about to loop back)
            int nextIndex = (currentTrackIndex + 1) % trackPoints.size();
            bool isLastSegment = (nextIndex == 0);

            if (isLastSegment && trackProgress >= 0.7f) {
                blurring = true;
            }


            if (trackProgress >= 1.0f) {
                trackProgress = 0.0f;
                currentTrackIndex = (currentTrackIndex + 1) % trackPoints.size();

                if (currentTrackIndex == 0) {
					blurring = false;
                    timeFlip = true;
					deblurring = true;
                }

                start = trackPoints[currentTrackIndex];
                end = trackPoints[(currentTrackIndex + 1) % trackPoints.size()];
            }

            position = start.position + (end.position - start.position) * trackProgress;

            float yawDiff = end.yaw - start.yaw;
            if (yawDiff > 180.0f) yawDiff -= 360.0f;
            if (yawDiff < -180.0f) yawDiff += 360.0f;

            pitch = start.pitch + (end.pitch - start.pitch) * trackProgress;
            yaw = start.yaw + yawDiff * trackProgress;

            if (yaw < 0) yaw += 360.0f;
            if (yaw > 360.0f) yaw -= 360.0f;

            float t = trackProgress * trackProgress * (3.0f - 2.0f * trackProgress);
            position = start.position + (end.position - start.position) * t;
            pitch = start.pitch + (end.pitch - start.pitch) * t;
            yaw = start.yaw + yawDiff * t;
        }
    }

        if (Window::GetKeyboard()->KeyTriggered(KEYBOARD_1)) {
			blurring = false;
            freeMove = !freeMove;
    }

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