#include "interface.h"

#include "../deps/imgui/backends/imgui_impl_glut.h"
#include "../deps/imgui/backends/imgui_impl_opengl3.h"
#include "LOD.h"
#include "scene.h"

Interface::Interface() :
    m_initialized(false),
    m_showDemoWindow(false),
    m_scene(nullptr),
    m_rayTracingRenderer(),
    m_objectSelected(false),
    m_selectedHit()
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

    ImGui::SeparatorText("Object Selectionné");
    if (!m_objectSelected)
    {
        ImGui::TextDisabled("Aucun objet selectionne");
    }
    else if (m_scene != nullptr)
    {
        ObjectInstance &object = m_scene->objectInstance(static_cast<Scene::ObjectInstanceID>(m_selectedHit.objectIndex));
        Mesh &current = m_scene->mesh(object.meshID());

        ImGui::Text("ObjetInstance Index: %zu", m_selectedHit.objectIndex);
        ImGui::Text("Nb Triangle: %zu", current.triangles().size());
        ImGui::Text("Maillage actif Index: %u", object.meshID());
        ImGui::Text("LOD Utilisé: %s", object.lod()->type() == LOD::Type::Discrete? "Discret": (object.lod()->type() == LOD::Type::DitheredCrossFade? "Dithered": (object.lod()->type() == LOD::Type::AlphaCrossFade? "Alpha": "Continuous")));

        const glm::vec3 &translation = object.translation();
        const glm::vec3 &rotation = object.rotation();
        const glm::vec3 &scaling = object.scaling();
        ImGui::Text("Position: (%.3f, %.3f, %.3f)", translation.x, translation.y, translation.z);
        ImGui::Text("Rotation: (%.3f, %.3f, %.3f)", rotation.x, rotation.y, rotation.z);
        ImGui::Text("Echelle: (%.3f, %.3f, %.3f)", scaling.x, scaling.y, scaling.z);
    }

    ImGui::SeparatorText("Performances");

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

void Interface::setScene(Scene *scene)
{
    m_scene = scene;
}

void Interface::pick(int mouseX, int mouseY,
                     unsigned int viewportWidth, unsigned int viewportHeight)
{
    if (m_scene == nullptr)
        return;

    RayHit hit;
    m_objectSelected = m_rayTracingRenderer.raycast(
        *m_scene, mouseX, mouseY, viewportWidth, viewportHeight, hit);

    if (m_objectSelected)
        m_selectedHit = hit;
}
