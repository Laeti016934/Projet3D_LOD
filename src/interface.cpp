#include "interface.h"

#include "../deps/imgui/backends/imgui_impl_glut.h"
#include "../deps/imgui/backends/imgui_impl_opengl3.h"

Interface::Interface() :
    m_initialized(false),
    m_showDemoWindow(false)
{
}

Interface::~Interface()
{
    shutdown();
}

void Interface::initialize()
{
    if (m_initialized)
        return;

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGuiIO &io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    ImGui::StyleColorsDark();

    ImGui_ImplGLUT_Init();
    ImGui_ImplOpenGL3_Init("#version 130");

    m_initialized = true;
}

void Interface::shutdown()
{
    if (!m_initialized)
        return;

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGLUT_Shutdown();
    ImGui::DestroyContext();
    m_initialized = false;
}

void Interface::newFrame()
{
    if (!m_initialized)
        return;

    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGLUT_NewFrame();
    ImGui::NewFrame();
}

void Interface::render()
{
    if (!m_initialized)
        return;

    if (m_showDemoWindow)
        ImGui::ShowDemoWindow(&m_showDemoWindow);

    ImGui::Begin("Parametres");
    ImGui::Text("Interface ImGui");
    ImGui::Checkbox("Afficher la fenetre de demonstration", &m_showDemoWindow);

    ImGuiIO &io = ImGui::GetIO();
    ImGui::Text("Application moyenne %.3f ms/frame (%.1f FPS)",
               1000.0f / io.Framerate, io.Framerate);
    ImGui::End();

    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

bool Interface::wantsCaptureMouse() const
{
    return m_initialized && ImGui::GetIO().WantCaptureMouse;
}

bool Interface::wantsCaptureKeyboard() const
{
    return m_initialized && ImGui::GetIO().WantCaptureKeyboard;
}

void Interface::reshape(int width, int height)
{
    if (m_initialized)
        ImGui_ImplGLUT_ReshapeFunc(width, height);
}

void Interface::mouse(int button, int state, int x, int y)
{
    if (m_initialized)
        ImGui_ImplGLUT_MouseFunc(button, state, x, y);
}

void Interface::motion(int x, int y)
{
    if (m_initialized)
        ImGui_ImplGLUT_MotionFunc(x, y);
}

void Interface::keyboard(unsigned char key, int x, int y)
{
    if (m_initialized)
        ImGui_ImplGLUT_KeyboardFunc(key, x, y);
}
