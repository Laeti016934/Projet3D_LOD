#pragma once

#include "../deps/imgui/imgui.h"
#include "raytracingrenderer.h"

class Scene;

class Interface
{
public:
    Interface();
    ~Interface();

    void initialize();
    void shutdown();
    void newFrame();
    void render();

    bool wantsCaptureMouse() const;
    bool wantsCaptureKeyboard() const;

    void reshape(int width, int height);
    void mouse(int button, int state, int x, int y);
    void motion(int x, int y);
    void keyboard(unsigned char key, int x, int y);
    void setScene(Scene *scene);
    void pick(int mouseX, int mouseY,
              unsigned int viewportWidth, unsigned int viewportHeight);

private:
    bool m_initialized;
    bool m_showDemoWindow;
    Scene *m_scene;
    RayTracingRenderer m_rayTracingRenderer;
    bool m_objectSelected;
    RayHit m_selectedHit;
};
