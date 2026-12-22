#pragma once

#include "../deps/imgui/imgui.h"
#include "raytracingrenderer.h"
#include <array>
#include <glm/ext/vector_float3.hpp>
#include <string>
#include <vector>
#include <cstddef>

class Scene;
class OpenGLRenderer;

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
    void setOpenGLRenderer(OpenGLRenderer *renderer);
    void pick(int mouseX, int mouseY,
              unsigned int viewportWidth, unsigned int viewportHeight);

private:
    void scanDataMeshes();
    void updateMouseOverInterface(int x, int y);
    void renderSceneManagement();
    void scanDataScenes();
    void renderSceneImport();
    void renderSceneOutliner();
    void selectObject(std::size_t objectIndex, bool highlight = false);
    void clearScene();
    void renderSceneDeletion();
    void replaceScene(const std::string &filename);

    bool m_initialized;
    bool m_showDemoWindow;
    Scene *m_scene;
    OpenGLRenderer *m_openGLRenderer;
    RayTracingRenderer m_rayTracingRenderer;
    bool m_objectSelected;
    bool m_mouseOverInterface;
    ImVec2 m_interfaceMin;
    ImVec2 m_interfaceMax;
    RayHit m_selectedHit;
    glm::vec3 m_editPosition;
    glm::vec3 m_editRotation;
    glm::vec3 m_editScaling;

    int m_lodTypeIndex;
    int m_lodLevelCount;
    float m_lodCrossFadeRange;
    float m_lodContinuousMinDistance;
    float m_lodContinuousMaxDistance;
    bool m_lodManualProgressEnabled;
    float m_lodManualProgress;
    std::array<float, 8> m_lodDistances;
    std::array<float, 8> m_lodReductions;

    std::vector<std::string> m_dataMeshPaths;
    std::vector<std::string> m_dataMeshNames;
    int m_selectedDataMeshIndex;


    // Scene management
    int m_newObjectMeshIndex;

    glm::vec3 m_newObjectPosition;
    glm::vec3 m_newObjectRotation;
    glm::vec3 m_newObjectScaling;

    std::string m_sceneManagementMessage;

    
    ImVec2 m_sceneManagementMin;
    ImVec2 m_sceneManagementMax;

    // Scene import
    std::vector<std::string> m_dataSceneNames;
    std::vector<std::string> m_dataScenePaths;
    int m_newSceneIndex = 0;

    // Import mode: 0 = Add, 1 = Replace
    int m_sceneImportMode = 0;

    // Scene waiting for replacement confirmation
    std::string m_pendingScenePath;

    // Scene outliner
    ImVec2 m_sceneOutlinerMin = ImVec2(0.0f, 0.0f);
    ImVec2 m_sceneOutlinerMax = ImVec2(0.0f, 0.0f);

    // Object search
    char m_objectSearchBuffer[256] = {};

    // Object renaming
    char m_objectNameBuffer[256] = {};
    std::string m_sceneOutlinerMessage;
};
