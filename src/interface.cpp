#include "interface.h"

#include "../deps/imgui/backends/imgui_impl_glut.h"
#include "../deps/imgui/backends/imgui_impl_opengl3.h"
#include "LOD.h"
#include "MeshSimplification.h"
#include "openglrenderer.h"
#include "scene.h"
#include "SceneLoader.h"
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <dirent.h>
#include <memory>
#include <cctype>
#include <cstdio>

static std::string toLowerCase(std::string text)
{
    std::transform(
        text.begin(),
        text.end(),
        text.begin(),
        [](unsigned char c)
        {
            return std::tolower(c);
        }
    );

    return text;
}

Interface::Interface() :
    m_initialized(false),
    m_showDemoWindow(false),
    m_scene(nullptr),
    m_openGLRenderer(nullptr),
    m_rayTracingRenderer(),
    m_objectSelected(false),
    m_mouseOverInterface(false),
    m_interfaceMin(0.0f, 0.0f),
    m_interfaceMax(0.0f, 0.0f),
    m_selectedHit(),
    m_editPosition(0.0f),
    m_editRotation(0.0f),
    m_editScaling(1.0f),
    m_lodTypeIndex(0),
    m_lodLevelCount(2),
    m_lodCrossFadeRange(8.0f),
    m_lodContinuousMinDistance(20.0f),
    m_lodContinuousMaxDistance(80.0f),
    m_lodManualProgressEnabled(false),
    m_lodManualProgress(0.0f),
    m_lodDistances{20.0f, 40.0f, 60.0f, 80.0f, 100.0f, 120.0f, 140.0f, 160.0f},
    m_lodReductions{50.0f, 80.0f, 90.0f, 95.0f, 97.0f, 98.0f, 99.0f, 99.0f},
    m_dataMeshPaths(),
    m_dataMeshNames(),
    m_selectedDataMeshIndex(-1),
    m_newObjectMeshIndex(0),
    m_newObjectPosition(0.0f),
    m_newObjectRotation(0.0f),
    m_newObjectScaling(1.0f),
    m_sceneManagementMessage(),
    m_sceneManagementMin(0.0f, 0.0f),
    m_sceneManagementMax(0.0f, 0.0f)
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

    // Register additional ImGui keyboard callbacks
    glutKeyboardUpFunc(ImGui_ImplGLUT_KeyboardUpFunc);
    glutSpecialFunc(ImGui_ImplGLUT_SpecialFunc);
    glutSpecialUpFunc(ImGui_ImplGLUT_SpecialUpFunc);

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
    m_interfaceMin = ImGui::GetWindowPos();
    m_interfaceMax = ImVec2(m_interfaceMin.x + ImGui::GetWindowSize().x,
                            m_interfaceMin.y + ImGui::GetWindowSize().y);

    ImGui::SeparatorText("Object Selectionné");
    if (!m_objectSelected)
    {
        ImGui::TextDisabled("Aucun objet selectionne");
    }
    else if (m_scene != nullptr)
    {
        ObjectInstance &object = m_scene->objectInstance(static_cast<Scene::ObjectInstanceID>(m_selectedHit.objectIndex));
        Mesh &current = m_scene->mesh(object.meshID());

        ImGui::Text("Nom : %s", object.name().c_str());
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

        ImGui::SeparatorText("LOD");

        const char *lodTypes[] = {"Discret", "Alpha Cross-Fade", "Dithered Cross-Fade", "Continu (Progressive Mesh)"};
        ImGui::Combo("Type de LOD", &m_lodTypeIndex, lodTypes, 4);

        if (m_lodTypeIndex == 1 || m_lodTypeIndex == 2)
        {
            ImGui::SliderFloat("Distance de transition", &m_lodCrossFadeRange, 0.0f, 50.0f, "%.1f");
        }
        else if (m_lodTypeIndex == 3)
        {
            bool continuousSettingsChanged = false;
            continuousSettingsChanged |= ImGui::SliderFloat(
                "Distance min", &m_lodContinuousMinDistance, 0.0f, 999.0f, "%.1f");
            if (m_lodContinuousMaxDistance <= m_lodContinuousMinDistance)
                m_lodContinuousMaxDistance = m_lodContinuousMinDistance + 1.0f;
            continuousSettingsChanged |= ImGui::SliderFloat(
                "Distance max", &m_lodContinuousMaxDistance,
                m_lodContinuousMinDistance + 1.0f, 1000.0f, "%.1f");
            continuousSettingsChanged |= ImGui::Checkbox(
                "Activer la transition manuelle", &m_lodManualProgressEnabled);
            if (m_lodManualProgressEnabled)
            {
                continuousSettingsChanged |= ImGui::SliderFloat(
                    "Progression manuelle", &m_lodManualProgress, 0.0f, 100.0f, "%.0f%%");
            }

            if (lod && lod->type() == LOD::Type::Continuous && continuousSettingsChanged)
            {
                lod->setContinuousRange(m_lodContinuousMinDistance, m_lodContinuousMaxDistance);
                lod->setManualProgress(m_lodManualProgressEnabled, m_lodManualProgress / 100.0f);
                object.updateLOD(m_scene->camera().position());
            }
        }

        if (m_lodTypeIndex != 3)
        {
            ImGui::SliderInt("Nombre de niveaux", &m_lodLevelCount, 1, 8);

            for (int i = 0; i < m_lodLevelCount; ++i)
            {
                ImGui::PushID(i);
                ImGui::Text("Niveau %d", i + 1);
                ImGui::SliderFloat("Distance d'activiation", &m_lodDistances[i], 1.0f, 500.0f, "%.1f");
                ImGui::SliderFloat("Reduction du mesh (%)", &m_lodReductions[i], 1.0f, 99.0f, "%.1f%%");
                ImGui::PopID();
            }
        }

        if (ImGui::Button("Attribuer ce LOD"))
        {
            LOD::Type lodType = LOD::Type::Discrete;
            if (m_lodTypeIndex == 1)
                lodType = LOD::Type::AlphaCrossFade;
            else if (m_lodTypeIndex == 2)
                lodType = LOD::Type::DitheredCrossFade;
            else if (m_lodTypeIndex == 3)
                lodType = LOD::Type::Continuous;

            Mesh baseMesh;
            Scene::MeshID baseMeshID = object.meshID();
            if (lod)
            {
                baseMesh = lod->level(0).mesh;
                baseMeshID = lod->level(0).meshID;
            }
            else
            {
                baseMesh = current;
            }
            auto newLod = std::make_shared<LOD>(baseMesh, baseMeshID, lodType, m_lodCrossFadeRange);

            if (lodType == LOD::Type::Continuous)
            {
                newLod->setContinuousRange(
                    m_lodContinuousMinDistance, m_lodContinuousMaxDistance);
                newLod->setManualProgress(
                    m_lodManualProgressEnabled, m_lodManualProgress / 100.0f);
                newLod->setProgressiveMesh(
                    MeshSimplification::buildProgressive(baseMesh));
                const Scene::MeshID progressiveMeshID = m_scene->addMesh(baseMesh);
                newLod->addLevel(m_lodContinuousMinDistance, baseMesh, progressiveMeshID);
            }
            else
            {
                for (int i = 0; i < m_lodLevelCount; ++i)
                {
                    const float remainingRatio = (100.0f - m_lodReductions[i]) / 100.0f;
                    Mesh reducedMesh = MeshSimplification::simplify(baseMesh, remainingRatio);
                    const Scene::MeshID reducedMeshID = m_scene->addMesh(reducedMesh);
                    newLod->addLevel(m_lodDistances[i], reducedMesh, reducedMeshID);
                }
            }

            if (m_openGLRenderer != nullptr)
                m_openGLRenderer->uploadScene(*m_scene);

            object.setLOD(newLod);
            object.updateLOD(m_scene->camera().position());
        }

        if (lod && ImGui::Button("Supprimer le LOD"))
        {
            object.setLOD(nullptr);
        }

        ImGui::SeparatorText("Mesh");

        if (m_dataMeshNames.empty())
        {
            ImGui::TextDisabled("Aucun mesh .off trouve dans data/");
        }
        else
        {
            ImGui::BeginChild("MeshDataList", ImVec2(0.0f, 150.0f), true);
            for (int i = 0; i < static_cast<int>(m_dataMeshNames.size()); ++i)
            {
                if (ImGui::Selectable(m_dataMeshNames[i].c_str(), m_selectedDataMeshIndex == i))
                    m_selectedDataMeshIndex = i;
            }
            ImGui::EndChild();

            if (m_selectedDataMeshIndex >= 0)
            {
                ImGui::Text("Mesh selectionne: %s", m_dataMeshNames[m_selectedDataMeshIndex].c_str());
                if (ImGui::Button("Appliquer le Mesh a l'objet"))
                {
                    Mesh impostorMesh;
                    impostorMesh.load(m_dataMeshPaths[m_selectedDataMeshIndex]);
                    const Scene::MeshID impostorMeshID = m_scene->addMesh(impostorMesh);

                    if (m_openGLRenderer != nullptr)
                        m_openGLRenderer->uploadScene(*m_scene);

                    object.setLOD(nullptr);
                    object.setActiveMeshID(impostorMeshID);
                    object.updateLOD(m_scene->camera().position());
                }
            }
        }
    }

    ImGui::SeparatorText("Performances");

    ImGuiIO &io = ImGui::GetIO();
    ImGui::Text("Application moyenne %.3f ms/frame (%.1f FPS)",
               1000.0f / io.Framerate, io.Framerate);
    ImGui::End();

    renderSceneManagement();
    renderSceneOutliner();

    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

void Interface::replaceScene(const std::string &filename)
{
    // Check scene and renderer validity
    if (!m_scene || !m_openGLRenderer)
    {
        m_sceneManagementMessage =
            "Erreur : scene ou renderer indisponible.";

        return;
    }

    // Load the new scene into a temporary scene
    Scene temporaryScene;

    const bool success = SceneLoader::loadScene(
        filename,
        temporaryScene
    );

    // Preserve the current scene if loading fails
    if (!success)
    {
        m_sceneManagementMessage =
            "Erreur lors de l'importation : " +
            filename +
            ". La scene actuelle est conservee.";

        return;
    }

    // Clear the current scene and GPU resources
    clearScene();

    // Transfer the new scene content
    m_scene->replaceContent(temporaryScene);

    // Upload the new scene to the GPU
    m_openGLRenderer->uploadScene(*m_scene);

    // Update status message
    m_sceneManagementMessage =
        "Scene remplacee : " + filename;
}

void Interface::renderSceneImport()
{
    ImGui::SeparatorText("Importer une scene");

    // Refresh available scene files
    if (ImGui::Button("Actualiser la liste"))
    {
        scanDataScenes();
    }

    if (m_dataSceneNames.empty())
    {
        ImGui::TextDisabled(
            "Aucune scene GLB ou glTF disponible."
        );

        return;
    }

    // Ensure the selected scene index is valid
    if (m_newSceneIndex < 0 ||
        m_newSceneIndex >=
            static_cast<int>(m_dataSceneNames.size()))
    {
        m_newSceneIndex = 0;
    }

    // Scene selection
    if (ImGui::BeginCombo(
            "Scene##SceneImport",
            m_dataSceneNames[m_newSceneIndex].c_str()))
    {
        for (int i = 0;
             i < static_cast<int>(m_dataSceneNames.size());
             ++i)
        {
            const bool isSelected =
                (m_newSceneIndex == i);

            if (ImGui::Selectable(
                    m_dataSceneNames[i].c_str(),
                    isSelected))
            {
                m_newSceneIndex = i;
            }

            if (isSelected)
            {
                ImGui::SetItemDefaultFocus();
            }
        }

        ImGui::EndCombo();
    }

    // =========================
    // Import mode
    // =========================

    ImGui::Spacing();

    ImGui::Text("Mode d'importation");

    ImGui::RadioButton(
        "Ajouter a la scene actuelle",
        &m_sceneImportMode,
        0
    );

    ImGui::RadioButton(
        "Remplacer la scene actuelle",
        &m_sceneImportMode,
        1
    );

    ImGui::Spacing();

    // =========================
    // Import selected scene
    // =========================

    if (ImGui::Button("Importer la scene"))
    {
        if (!m_scene || !m_openGLRenderer)
        {
            m_sceneManagementMessage =
                "Erreur : scene ou renderer indisponible.";

            return;
        }

        const std::string &filename =
            m_dataScenePaths[m_newSceneIndex];

        // Add to the current scene
        if (m_sceneImportMode == 0)
        {
            const bool success = SceneLoader::loadScene(
                filename,
                *m_scene
            );

            if (success)
            {
                // Update GPU resources
                m_openGLRenderer->uploadScene(*m_scene);

                m_sceneManagementMessage =
                    "Scene importee : " +
                    m_dataSceneNames[m_newSceneIndex];
            }
            else
            {
                m_sceneManagementMessage =
                    "Erreur lors de l'importation : " +
                    m_dataSceneNames[m_newSceneIndex];
            }
        }

        // Replace the current scene
        else
        {
            m_pendingScenePath = filename;

            // No confirmation needed for an empty scene
            if (m_scene->objectInstances().empty() &&
                m_scene->meshes().empty())
            {
                replaceScene(m_pendingScenePath);

                m_pendingScenePath.clear();
            }
            else
            {
                ImGui::OpenPopup(
                    "Confirmation de remplacement"
                );
            }
        }
    }

    // =========================
    // Replacement confirmation
    // =========================

    ImGui::SetNextWindowPos(
        ImGui::GetMainViewport()->GetCenter(),
        ImGuiCond_Appearing,
        ImVec2(0.5f, 0.5f)
    );

    if (ImGui::BeginPopupModal(
            "Confirmation de remplacement",
            nullptr,
            ImGuiWindowFlags_AlwaysAutoResize))
    {
        ImGui::Text(
            "Voulez-vous remplacer la scene actuelle ?"
        );

        ImGui::Spacing();

        ImGui::Text(
            "Nouvelle scene : %s",
            m_pendingScenePath.c_str()
        );

        ImGui::Text(
            "Nombre d'objets actuels : %zu",
            m_scene->objectInstances().size()
        );

        ImGui::Text(
            "Nombre de meshes actuels : %zu",
            m_scene->meshes().size()
        );

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        ImGui::TextDisabled(
            "Les objets actuels et leurs LOD seront supprimes."
        );

        ImGui::TextDisabled(
            "Cette action est irreversible."
        );

        ImGui::Spacing();

        // Confirm replacement
        if (ImGui::Button(
                "Remplacer",
                ImVec2(120.0f, 0.0f)))
        {
            replaceScene(m_pendingScenePath);

            m_pendingScenePath.clear();

            ImGui::CloseCurrentPopup();
        }

        ImGui::SameLine();

        // Cancel replacement
        if (ImGui::Button(
                "Annuler",
                ImVec2(120.0f, 0.0f)))
        {
            m_pendingScenePath.clear();

            ImGui::CloseCurrentPopup();
        }

        ImGui::EndPopup();
    }
}

void Interface::clearScene()
{
    // Check scene and renderer validity
    if (m_scene == nullptr || m_openGLRenderer == nullptr)
    {
        return;
    }

    // Reset object highlight
    m_openGLRenderer->clearObjectHighlight();

    // Reset object selection
    m_objectSelected = false;
    m_selectedHit = RayHit{};

    // Reset transformation fields
    m_editPosition = glm::vec3(0.0f);
    m_editRotation = glm::vec3(0.0f);
    m_editScaling = glm::vec3(1.0f);

    // Reset scene outliner
    m_objectSearchBuffer[0] = '\0';
    m_objectNameBuffer[0] = '\0';
    m_sceneOutlinerMessage.clear();

    // Release GPU resources
    m_openGLRenderer->unloadScene();

    // Remove all object instances and meshes
    m_scene->clear();

    // Update status message
    m_sceneManagementMessage = "La scene a ete videe.";
}

void Interface::renderSceneDeletion()
{
    ImGui::SeparatorText("Gestion de la scene");

    // Disable deletion when the scene is empty
    const bool sceneEmpty =
        m_scene->objectInstances().empty() &&
        m_scene->meshes().empty();

    ImGui::BeginDisabled(sceneEmpty);

    if (ImGui::Button("Vider la scene"))
    {
        ImGui::OpenPopup(
            "Confirmation de suppression de la scene"
        );
    }

    ImGui::EndDisabled();

    // Center the confirmation window
    ImGui::SetNextWindowPos(
        ImGui::GetMainViewport()->GetCenter(),
        ImGuiCond_Appearing,
        ImVec2(0.5f, 0.5f)
    );

    if (ImGui::BeginPopupModal(
            "Confirmation de suppression de la scene",
            nullptr,
            ImGuiWindowFlags_AlwaysAutoResize))
    {
        ImGui::Text(
            "Voulez-vous vraiment vider la scene ?"
        );

        ImGui::Spacing();

        ImGui::Text(
            "Nombre d'objets : %zu",
            m_scene->objectInstances().size()
        );

        ImGui::Text(
            "Nombre de meshes : %zu",
            m_scene->meshes().size()
        );

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        ImGui::TextDisabled(
            "Tous les objets et leurs LOD seront supprimes."
        );

        ImGui::TextDisabled(
            "Cette action est irreversible."
        );

        ImGui::Spacing();

        // Confirm deletion
        if (ImGui::Button(
                "Vider la scene",
                ImVec2(120.0f, 0.0f)))
        {
            clearScene();

            ImGui::CloseCurrentPopup();
        }

        ImGui::SameLine();

        // Cancel deletion
        if (ImGui::Button(
                "Annuler",
                ImVec2(120.0f, 0.0f)))
        {
            ImGui::CloseCurrentPopup();
        }

        ImGui::EndPopup();
    }
}

void Interface::renderSceneManagement()
{
    const bool visible = ImGui::Begin("Scene Management");

    // Store window boundaries
    m_sceneManagementMin = ImGui::GetWindowPos();

    m_sceneManagementMax = ImVec2(
        m_sceneManagementMin.x + ImGui::GetWindowSize().x,
        m_sceneManagementMin.y + ImGui::GetWindowSize().y
    );

    if (!visible)
    {
        ImGui::End();
        return;
    }

    ImGui::SeparatorText("Ajouter un objet");

    if (m_scene == nullptr || m_openGLRenderer == nullptr)
    {
        ImGui::TextDisabled("Aucune scene disponible");
        ImGui::End();
        return;
    }

    if (m_dataMeshNames.empty())
    {
        ImGui::TextDisabled("Aucun mesh .off trouve dans data/");
    }
    else
    {

        // Ensure the selected mesh index is valid
        if (m_newObjectMeshIndex < 0 ||
            m_newObjectMeshIndex >= static_cast<int>(m_dataMeshNames.size()))
        {
            m_newObjectMeshIndex = 0;
        }

        // Mesh selection
        if (ImGui::BeginCombo(
                "Mesh",
                m_dataMeshNames[m_newObjectMeshIndex].c_str()))
        {
            for (int i = 0;
                i < static_cast<int>(m_dataMeshNames.size());
                ++i)
            {
                bool selected = (m_newObjectMeshIndex == i);

                if (ImGui::Selectable(
                        m_dataMeshNames[i].c_str(), selected))
                {
                    m_newObjectMeshIndex = i;
                }

                if (selected)
                    ImGui::SetItemDefaultFocus();
            }

            ImGui::EndCombo();
        }

        // Object transformations
        ImGui::DragFloat3(
            "Position",
            &m_newObjectPosition.x,
            0.05f
        );

        ImGui::DragFloat3(
            "Rotation (deg)",
            &m_newObjectRotation.x,
            1.0f
        );

        ImGui::DragFloat3(
            "Echelle",
            &m_newObjectScaling.x,
            0.01f,
            0.001f,
            100.0f,
            "%.3f",
            ImGuiSliderFlags_AlwaysClamp
        );

        // Add the object to the scene
        if (ImGui::Button("Ajouter l'objet"))
        {
            bool success = SceneLoader::loadObject(
                m_dataMeshPaths[m_newObjectMeshIndex],
                *m_scene,
                m_newObjectPosition,
                m_newObjectScaling,
                glm::radians(m_newObjectRotation)
            );

            if (success)
            {
                m_openGLRenderer->uploadScene(*m_scene);

                m_sceneManagementMessage =
                    "Objet ajoute : " +
                    m_dataMeshNames[m_newObjectMeshIndex];
            }
            else
            {
                m_sceneManagementMessage =
                    "Erreur lors du chargement de l'objet";
            }
        }
    }

    // Import a 3D scene
    renderSceneImport();

    // Scene deletion
    renderSceneDeletion();

    // Display loading status
    if (!m_sceneManagementMessage.empty())
    {
        ImGui::TextWrapped(
            "%s",
            m_sceneManagementMessage.c_str()
        );
    }

    ImGui::End();
}

void Interface::renderSceneOutliner()
{
    ImGui::SetNextWindowSize(
        ImVec2(300.0f, 450.0f),
        ImGuiCond_FirstUseEver
    );

    const bool visible = ImGui::Begin("Scene Outliner");

    // Store window boundaries
    m_sceneOutlinerMin = ImGui::GetWindowPos();

    m_sceneOutlinerMax = ImVec2(
        m_sceneOutlinerMin.x + ImGui::GetWindowSize().x,
        m_sceneOutlinerMin.y + ImGui::GetWindowSize().y
    );

    if (!visible)
    {
        ImGui::End();
        return;
    }

    // Check scene validity
    if (m_scene == nullptr)
    {
        ImGui::TextDisabled("Aucune scene disponible");
        ImGui::End();
        return;
    }

    auto &objects = m_scene->objectInstances();

    // Display object count
    ImGui::Text("Nombre d'objets : %zu", objects.size());

    // =========================
    // Object search
    // =========================

    ImGui::SetNextItemWidth(
        -ImGui::CalcTextSize("X").x
        - ImGui::GetStyle().FramePadding.x * 2.0f
        - ImGui::GetStyle().ItemSpacing.x
    );

    ImGui::InputTextWithHint(
        "##ObjectSearch",
        "Rechercher un objet...",
        m_objectSearchBuffer,
        sizeof(m_objectSearchBuffer)
    );

    ImGui::SameLine();

    if (ImGui::Button("X##ClearSearch"))
    {
        m_objectSearchBuffer[0] = '\0';
    }

    const std::string searchQuery =
        toLowerCase(m_objectSearchBuffer);

    // Retrieve matching object indices
    std::vector<std::size_t> filteredObjects;

    filteredObjects.reserve(objects.size());

    for (std::size_t i = 0; i < objects.size(); ++i)
    {
        const std::string objectName =
            toLowerCase(objects[i].name());

        if (searchQuery.empty() ||
            objectName.find(searchQuery) != std::string::npos)
        {
            filteredObjects.push_back(i);
        }
    }

    ImGui::Text(
        "Resultats : %zu / %zu",
        filteredObjects.size(),
        objects.size()
    );

    ImGui::Separator();

    // =========================
    // Object list
    // =========================

    const float footerHeight =
        ImGui::GetFrameHeightWithSpacing() * 5.0f;

    if (ImGui::BeginChild(
        "ObjectList",
        ImVec2(0.0f, -footerHeight),
        ImGuiChildFlags_Borders))
    {
        if (objects.empty())
        {
            ImGui::TextDisabled("La scene est vide");
        }
        else if (filteredObjects.empty())
        {
            ImGui::TextDisabled("Aucun resultat");
        }

        for (std::size_t i : filteredObjects)
        {
            const ObjectInstance &object = objects[i];

            const bool selected =
                m_objectSelected &&
                m_selectedHit.objectIndex == i;

            // Use the original object index as ImGui ID
            ImGui::PushID(static_cast<int>(i));

            if (ImGui::Selectable(
                object.name().c_str(),
                selected))
            {
                selectObject(i, true);
            }

            ImGui::PopID();
        }
    }

    ImGui::EndChild();

    // =========================
    // Selected object
    // =========================

    ImGui::SeparatorText("Objet selectionne");

    if (m_objectSelected &&
        m_selectedHit.objectIndex < objects.size())
    {
        ObjectInstance &object =
            objects[m_selectedHit.objectIndex];

        ImGui::Text(
            "ID : %zu",
            m_selectedHit.objectIndex
        );

        ImGui::InputText(
            "Nom",
            m_objectNameBuffer,
            sizeof(m_objectNameBuffer)
        );

        if (ImGui::Button("Renommer"))
        {
            std::string newName = m_objectNameBuffer;

            // Remove leading and trailing whitespace
            const std::size_t first =
                newName.find_first_not_of(" \t\r\n");

            const std::size_t last =
                newName.find_last_not_of(" \t\r\n");

            if (first == std::string::npos)
            {
                m_sceneOutlinerMessage =
                    "Erreur : le nom ne peut pas etre vide.";
            }
            else
            {
                newName = newName.substr(
                    first,
                    last - first + 1
                );

                object.setName(newName);

                // Synchronize the input field
                std::snprintf(
                    m_objectNameBuffer,
                    sizeof(m_objectNameBuffer),
                    "%s",
                    object.name().c_str()
                );

                m_sceneOutlinerMessage =
                    "Objet renomme : " + newName;
            }
        }

        // Object deletion
        ImGui::SameLine();

        if (ImGui::Button("Supprimer l'objet"))
        {
            ImGui::OpenPopup("Confirmation de suppression");
        }

    }
    else
    {
        ImGui::TextDisabled("Aucun objet selectionne");
    }

    // ==============================
    // Object deletion confirmation
    // ==============================

    // Center the confirmation window
    ImGui::SetNextWindowPos(
        ImGui::GetMainViewport()->GetCenter(),
        ImGuiCond_Appearing,
        ImVec2(0.5f, 0.5f)
    );

    if (ImGui::BeginPopupModal(
            "Confirmation de suppression",
            nullptr,
            ImGuiWindowFlags_AlwaysAutoResize))
    {
        if (m_objectSelected &&
            m_selectedHit.objectIndex < objects.size())
        {
            const std::size_t objectIndex =
                m_selectedHit.objectIndex;

            const std::string objectName =
                objects[objectIndex].name();

            ImGui::Text("Voulez-vous supprimer cet objet ?");

            ImGui::Spacing();

            ImGui::Text("Nom : %s", objectName.c_str());
            ImGui::Text("ID : %zu", objectIndex);

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            ImGui::TextDisabled(
                "Cette action est irreversible."
            );

            ImGui::Spacing();

            // Confirm deletion
            if (ImGui::Button(
                    "Supprimer",
                    ImVec2(120.0f, 0.0f)))
            {
                const bool success =
                    m_scene->removeObjectInstance(
                        static_cast<Scene::ObjectInstanceID>(
                            objectIndex
                        )
                    );

                if (success)
                {
                    if (m_openGLRenderer != nullptr)
                    {
                        m_openGLRenderer->clearObjectHighlight();
                    }

                    // Reset object selection
                    m_objectSelected = false;
                    m_selectedHit = RayHit{};
                    m_objectNameBuffer[0] = '\0';

                    // Reset transformation fields
                    m_editPosition = glm::vec3(0.0f);
                    m_editRotation = glm::vec3(0.0f);
                    m_editScaling = glm::vec3(1.0f);

                    m_sceneOutlinerMessage =
                        "Objet supprime : " + objectName;
                }
                else
                {
                    m_sceneOutlinerMessage =
                        "Erreur lors de la suppression.";
                }

                ImGui::CloseCurrentPopup();
            }

            ImGui::SameLine();

            // Cancel deletion
            if (ImGui::Button(
                    "Annuler",
                    ImVec2(120.0f, 0.0f)))
            {
                ImGui::CloseCurrentPopup();
            }
        }
        else
        {
            // Close the popup if the selection is invalid
            ImGui::CloseCurrentPopup();
        }

        ImGui::EndPopup();
    }

    // Display status message
    if (!m_sceneOutlinerMessage.empty())
    {
        ImGui::TextWrapped(
            "%s",
            m_sceneOutlinerMessage.c_str()
        );
    }

    ImGui::End();
}

bool Interface::wantsCaptureMouse() const
{
    return m_initialized && m_mouseOverInterface;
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
        updateMouseOverInterface(x, y);
    }
}

void Interface::motion(int x, int y)
{
    if (m_initialized)
    {
        ImGui_ImplGLUT_MotionFunc(x, y);
        updateMouseOverInterface(x, y);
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

    // Reset previous object highlight
    if (m_openGLRenderer != nullptr)
    {
        m_openGLRenderer->clearObjectHighlight();
    }

    // Reset object selection
    m_objectSelected = false;
    m_selectedHit = RayHit{};

    // Reset scene outliner
    m_objectSearchBuffer[0] = '\0';
    m_objectNameBuffer[0] = '\0';
    m_sceneOutlinerMessage.clear();

    scanDataMeshes();
    scanDataScenes();
}

void Interface::scanDataMeshes()
{
    m_dataMeshPaths.clear();
    m_dataMeshNames.clear();
    m_selectedDataMeshIndex = -1;

    DIR *directory = opendir("data");
    if (directory == nullptr)
        return;

    for (dirent *entry = readdir(directory); entry != nullptr; entry = readdir(directory))
    {
        const std::string name(entry->d_name);
        if (name.size() >= 4 && name.compare(name.size() - 4, 4, ".off") == 0)
        {
            m_dataMeshNames.push_back(name);
            m_dataMeshPaths.push_back("data/" + name);
        }
    }
    closedir(directory);

    std::vector<std::size_t> order(m_dataMeshNames.size());
    for (std::size_t i = 0; i < order.size(); ++i)
        order[i] = i;
    std::sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
        return m_dataMeshNames[a] < m_dataMeshNames[b];
    });

    std::vector<std::string> sortedNames;
    std::vector<std::string> sortedPaths;
    sortedNames.reserve(order.size());
    sortedPaths.reserve(order.size());
    for (std::size_t index : order)
    {
        sortedNames.push_back(m_dataMeshNames[index]);
        sortedPaths.push_back(m_dataMeshPaths[index]);
    }
    m_dataMeshNames = std::move(sortedNames);
    m_dataMeshPaths = std::move(sortedPaths);

    if (!m_dataMeshNames.empty())
        m_selectedDataMeshIndex = 0;
}

void Interface::scanDataScenes()
{
    m_dataSceneNames.clear();
    m_dataScenePaths.clear();

    DIR *directory = opendir("data");

    if (!directory)
    {
        return;
    }

    struct dirent *entry;

    while ((entry = readdir(directory)) != nullptr)
    {
        std::string filename = entry->d_name;

        size_t dotPosition = filename.find_last_of('.');

        if (dotPosition == std::string::npos)
        {
            continue;
        }

        std::string extension = filename.substr(dotPosition);

        // Convert extension to lowercase
        std::transform(
            extension.begin(),
            extension.end(),
            extension.begin(),
            [](unsigned char c)
            {
                return std::tolower(c);
            }
        );

        // Keep supported scene formats
        if (extension == ".glb" || extension == ".gltf")
        {
            m_dataSceneNames.push_back(filename);
        }
    }

    closedir(directory);

    // Sort filenames alphabetically
    std::sort(
        m_dataSceneNames.begin(),
        m_dataSceneNames.end()
    );

    // Generate corresponding file paths
    for (const std::string &filename : m_dataSceneNames)
    {
        m_dataScenePaths.push_back("data/" + filename);
    }

    m_newSceneIndex = 0;
}

void Interface::setOpenGLRenderer(OpenGLRenderer *renderer)
{
    m_openGLRenderer = renderer;
}

void Interface::selectObject(std::size_t objectIndex, bool highlight)
{
    // Clear any previous object highlight
    if (m_openGLRenderer != nullptr)
    {
        m_openGLRenderer->clearObjectHighlight();
    }

    // Register the selected object
    m_objectSelected = true;
    m_selectedHit = RayHit{};
    m_selectedHit.objectIndex = objectIndex;

    // Start temporary highlighting if requested
    if (highlight && m_openGLRenderer != nullptr)
    {
        m_openGLRenderer->startObjectHighlight(objectIndex);
    }

    // Check object validity
    if (m_scene == nullptr ||
        objectIndex >= m_scene->objectInstances().size())
    {
        m_objectSelected = false;
        m_selectedHit = RayHit{};

        m_objectNameBuffer[0] = '\0';
        m_sceneOutlinerMessage.clear();

        return;
    }

    // Register the selected object
    m_objectSelected = true;
    m_selectedHit = RayHit{};
    m_selectedHit.objectIndex = objectIndex;

    ObjectInstance &object = m_scene->objectInstance(
        static_cast<Scene::ObjectInstanceID>(objectIndex)
    );

    // Retrieve object name
    std::snprintf(
        m_objectNameBuffer,
        sizeof(m_objectNameBuffer),
        "%s",
        object.name().c_str()
    );

    // Reset outliner status message
    m_sceneOutlinerMessage.clear();

    // Retrieve object transformations
    m_editPosition = object.translation();
    m_editScaling = object.scaling();
    m_editRotation = glm::degrees(object.rotation());

    // Reset default LOD parameters
    m_lodTypeIndex = 0;
    m_lodLevelCount = 2;
    m_lodCrossFadeRange = 8.0f;
    m_lodContinuousMinDistance = 20.0f;
    m_lodContinuousMaxDistance = 80.0f;
    m_lodManualProgressEnabled = false;
    m_lodManualProgress = 0.0f;

    m_lodDistances = {
        20.0f, 40.0f, 60.0f, 80.0f,
        100.0f, 120.0f, 140.0f, 160.0f
    };

    m_lodReductions = {
        50.0f, 80.0f, 90.0f, 95.0f,
        97.0f, 98.0f, 99.0f, 99.0f
    };

    // Retrieve the object's LOD
    const std::shared_ptr<LOD> &lod = object.lod();

    if (!lod || lod->levelCount() == 0)
    {
        return;
    }

    // Retrieve LOD type
    if (lod->type() == LOD::Type::Discrete)
        m_lodTypeIndex = 0;
    else if (lod->type() == LOD::Type::AlphaCrossFade)
        m_lodTypeIndex = 1;
    else if (lod->type() == LOD::Type::DitheredCrossFade)
        m_lodTypeIndex = 2;
    else
        m_lodTypeIndex = 3;

    // Retrieve continuous LOD parameters
    if (lod->type() == LOD::Type::Continuous)
    {
        m_lodContinuousMinDistance =
            lod->continuousMinDistance();

        m_lodContinuousMaxDistance =
            lod->continuousMaxDistance();

        m_lodManualProgressEnabled =
            lod->manualProgressEnabled();

        m_lodManualProgress =
            lod->manualProgress() * 100.0f;
    }

    // Retrieve LOD levels
    const std::size_t count = lod->levelCount();

    m_lodLevelCount = static_cast<int>(
        count > 1 ? count - 1 : 1
    );

    if (m_lodLevelCount > 8)
    {
        m_lodLevelCount = 8;
    }

    const std::size_t baseTriangleCount =
        lod->level(0).mesh.triangles().size();

    for (int i = 0; i < m_lodLevelCount; ++i)
    {
        const std::size_t lodIndex =
            static_cast<std::size_t>(i + 1);

        if (lodIndex < count)
        {
            const LOD::Level &level = lod->level(lodIndex);

            m_lodDistances[i] = level.minDistance;

            const std::size_t triangleCount =
                level.mesh.triangles().size();

            const float reduction = baseTriangleCount == 0
                ? 0.0f
                : 100.0f * (
                    1.0f -
                    static_cast<float>(triangleCount) /
                    static_cast<float>(baseTriangleCount)
                );

            m_lodReductions[i] =
                glm::clamp(reduction, 1.0f, 99.0f);
        }
    }
}

void Interface::pick(
    int mouseX,
    int mouseY,
    unsigned int viewportWidth,
    unsigned int viewportHeight)
{
    if (m_scene == nullptr)
    {
        return;
    }

    RayHit hit;

    const bool hitFound = m_rayTracingRenderer.raycast(
        *m_scene,
        mouseX,
        mouseY,
        viewportWidth,
        viewportHeight,
        hit
    );

    if (hitFound)
    {
        selectObject(hit.objectIndex);

        // Preserve the raycast intersection information
        m_selectedHit = hit;
    }
}

void Interface::updateMouseOverInterface(int x, int y)
{
    const bool overParameters =
        x >= m_interfaceMin.x &&
        x <= m_interfaceMax.x &&
        y >= m_interfaceMin.y &&
        y <= m_interfaceMax.y;

    const bool overSceneManagement =
        x >= m_sceneManagementMin.x &&
        x <= m_sceneManagementMax.x &&
        y >= m_sceneManagementMin.y &&
        y <= m_sceneManagementMax.y;

    const bool overSceneOutliner =
        x >= m_sceneOutlinerMin.x &&
        x <= m_sceneOutlinerMax.x &&
        y >= m_sceneOutlinerMin.y &&
        y <= m_sceneOutlinerMax.y;

    m_mouseOverInterface =
        overParameters ||
        overSceneManagement ||
        overSceneOutliner ||
        ImGui::GetIO().WantCaptureMouse;
}
