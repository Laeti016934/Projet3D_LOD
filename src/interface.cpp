#include "interface.h"

#include "../deps/imgui/backends/imgui_impl_glut.h"
#include "../deps/imgui/backends/imgui_impl_opengl3.h"
#include "LOD.h"
#include "scene.h"
#include <glm/gtc/matrix_transform.hpp>

Interface::Interface() :
    m_initialized(false),
    m_showDemoWindow(false),
    m_scene(nullptr),
    m_rayTracingRenderer(),
    m_objectSelected(false),
    m_mouseOverInterface(false),
    m_selectedHit(),
    m_editPosition(0.0f),
    m_editRotation(0.0f),
    m_editScaling(1.0f)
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
        const std::shared_ptr<LOD> &lod = object.lod();
        if (lod)
        {
            const char *lodName = lod->type() == LOD::Type::Discrete ? "Discret" :
                                  lod->type() == LOD::Type::DitheredCrossFade ? "Dithered" :
                                  lod->type() == LOD::Type::AlphaCrossFade ? "Alpha" : "Continuous";
            ImGui::Text("LOD Utilisé: %s", lodName);
        }
        else
        {
            ImGui::TextDisabled("LOD Utilisé: aucun");
        }

        const glm::vec3 &translation = object.translation();
        const glm::vec3 &rotation = object.rotation();
        const glm::vec3 &scaling = object.scaling();
        ImGui::Text("Position: (%.3f, %.3f, %.3f)", translation.x, translation.y, translation.z);
        ImGui::Text("Rotation: (%.3f, %.3f, %.3f)", rotation.x, rotation.y, rotation.z);
        ImGui::Text("Echelle: (%.3f, %.3f, %.3f)", scaling.x, scaling.y, scaling.z);

        ImGui::SeparatorText("Manipulation");

        bool changed = false;
        changed |= ImGui::DragFloat3("Position", &m_editPosition.x, 0.05f);
        changed |= ImGui::DragFloat3("Rotation (deg)", &m_editRotation.x, 1.0f);
        changed |= ImGui::DragFloat3("Echelle", &m_editScaling.x, 0.01f, 0.001f, 100.0f);

        if (changed)
        {
            object.setTranslation(m_editPosition);
            object.setRotation(glm::vec3(
                glm::radians(m_editRotation.x),
                glm::radians(m_editRotation.y),
                glm::radians(m_editRotation.z)));
            object.setScaling(m_editScaling);
            if (m_editRotation.x > 360)
            {
                m_editRotation.x -= 360;
            }
            if (m_editRotation.y > 360)
            {
                m_editRotation.y -= 360;
            }
            if (m_editRotation.z > 360)
            {
                m_editRotation.z -= 360;
            }
            if (m_editRotation.x < 0)
            {
                m_editRotation.x += 360;
            }
            if (m_editRotation.y < 0)
            {
                m_editRotation.y += 360;
            }
            if (m_editRotation.z < 0)
            {
                m_editRotation.z += 360;
            }
        }

        if (ImGui::Button("Reinitialiser la transformation"))
        {
            m_editPosition = glm::vec3(0.0f);
            m_editRotation = glm::vec3(0.0f);
            m_editScaling = glm::vec3(1.0f);
            object.setTranslation(m_editPosition);
            object.setRotation(glm::vec3(0.0f));
            object.setScaling(m_editScaling);
        }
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
    return m_initialized && (m_mouseOverInterface || ImGui::GetIO().WantCaptureMouse);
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
    {
        ImGui_ImplGLUT_MouseFunc(button, state, x, y);
        m_mouseOverInterface = ImGui::GetIO().WantCaptureMouse;
    }
}

void Interface::motion(int x, int y)
{
    if (m_initialized)
    {
        ImGui_ImplGLUT_MotionFunc(x, y);
        m_mouseOverInterface = ImGui::GetIO().WantCaptureMouse;
    }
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
    const bool hitFound = m_rayTracingRenderer.raycast(
        *m_scene, mouseX, mouseY, viewportWidth, viewportHeight, hit);

    if (hitFound)
    {
        m_objectSelected = true;
        m_selectedHit = hit;
        ObjectInstance &object = m_scene->objectInstance(
            static_cast<Scene::ObjectInstanceID>(m_selectedHit.objectIndex));
        m_editPosition = object.translation();
        m_editScaling = object.scaling();

        const glm::vec3 &rotation = object.rotation();
        m_editRotation = glm::vec3(
            glm::degrees(rotation.x),
            glm::degrees(rotation.y),
            glm::degrees(rotation.z));
    }
}
