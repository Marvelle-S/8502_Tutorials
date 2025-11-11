#include "../NCLGL/window.h"
#include "Renderer.h"

int main() {
    Window w("8502 Project: Marvelle Steven", 1280, 720, false);
    if (!w.HasInitialised()) {
        return -1;
    }

    Renderer renderer(w);
    if (!renderer.HasInitialised()) {
        return -1;
    }

    w.LockMouseToWindow(true);
    w.ShowOSPointer(false);

    while (w.UpdateWindow() && !Window::GetKeyboard()->KeyDown(KEYBOARD_ESCAPE)) {
        float dt = w.GetTimer()->GetTimeDeltaSeconds();

        // Handle input
        if (Window::GetKeyboard()->KeyDown(KEYBOARD_F5)) {
            Shader::ReloadAllShaders();
        }
        if (Window::GetKeyboard()->KeyDown(KEYBOARD_UP)) {
            renderer.BlurControl(true);
        }
        if (Window::GetKeyboard()->KeyDown(KEYBOARD_DOWN)) {
            renderer.BlurControl(false);
        }
        if (Window::GetKeyboard()->KeyTriggered(KEYBOARD_9)) {
            renderer.TimeSkip(false);
        }
        if (Window::GetKeyboard()->KeyTriggered(KEYBOARD_8)) {
            renderer.TimeSkip(true);
        }
        if (Window::GetKeyboard()->KeyTriggered(KEYBOARD_V)) {
            renderer.ToggleSplitScreen();
        }
        if (Window::GetKeyboard()->KeyTriggered(KEYBOARD_C)) {
            renderer.ToggleActiveCamera();
        }
        // In your window update/input handling:
        if (Window::GetKeyboard()->KeyTriggered(KEYBOARD_F)) {
            renderer.ToggleFog();
        }

        if (Window::GetKeyboard()->KeyTriggered(KEYBOARD_R)) {
            renderer.ToggleRain();
        }

        // Update scene (this handles camera updates internally)
        renderer.UpdateScene(dt);
        renderer.RenderScene();
        renderer.SwapBuffers();
    }

    return 0;
}