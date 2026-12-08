#pragma once

#include "../deps/imgui/imgui.h"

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

private:
    bool m_initialized;
    bool m_showDemoWindow;
};
