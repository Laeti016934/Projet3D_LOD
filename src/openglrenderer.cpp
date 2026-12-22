#include "openglrenderer.h"
#include "light.h"
#include "shader.h"
#include "LOD.h"

#include <algorithm>
#include <stdexcept>
#include <vector>

// Le alpha blending demande 2 pass pour être correctement intégré.

OpenGLRenderer::OpenGLRenderer() :
    m_programID(0),
    m_computeProgramID(0),
    m_modelMatrixUniformLocation(0),
    m_viewMatrixUniformLocation(0),
    m_projectionMatrixUniformLocation(0),
    m_light1OrientationUniformLocation(0),
    m_light1AmbientUniformLocation(0),
    m_light1DiffuseUniformLocation(0),
    m_light1SpecularUniformLocation(0),
    m_light1EnabledUniformLocation(0),
    m_positionBuffer(0),
    m_normalBuffer(0),
    m_elementBuffer(0),
    m_display_normals(false),
    m_screenWidth(1600),
    m_screenHeight(900),
    m_lodDitherEnabledUniformLocation(0),
    m_lodCrossFadeFactorUniformLocation(0),
    m_lodAlphaEnabledUniformLocation(0),
    m_lodCrossFadePassUniformLocation(0)
{}

OpenGLRenderer::~OpenGLRenderer()
{
    glDeleteProgram(m_programID);
    glDeleteProgram(m_computeProgramID);
}

void OpenGLRenderer::initialize()
{
    // Dark blue background
    glClearColor(0.0f, 0.0f, 0.4f, 0.0f);
    glCullFace (GL_BACK);
    glEnable (GL_CULL_FACE);
    glDepthFunc (GL_LESS);
    glEnable (GL_DEPTH_TEST);
    glClearColor (0.2f, 0.2f, 0.3f, 1.0f);

    m_display_normals = false;

    // Initialize GLEW
    glewExperimental = true; // Needed for core profile
    if (glewInit() != GLEW_OK) {
        fprintf(stderr, "Failed to initialize GLEW\n");
        return;
    }
    m_programID = load_shaders("vertex_shader.glsl", "fragment_shader.glsl");
    GLuint computeProgramID = load_compute_shader("compute_shader.glsl");
    m_computeProgramID = computeProgramID;
    if (m_computeProgramID == 0)
        fprintf(stderr, "Le compute shader n'a pas été chargé\n");
    fetchUniformLocations();
}

void OpenGLRenderer::fetchUniformLocations()
{
    m_light1OrientationUniformLocation = glGetUniformLocation(m_programID, "u_light1Orientation");

    m_light1AmbientUniformLocation = glGetUniformLocation(m_programID, "u_light1Ambient");
    m_light1DiffuseUniformLocation = glGetUniformLocation(m_programID, "u_light1Diffuse");
    m_light1SpecularUniformLocation = glGetUniformLocation(m_programID, "u_light1Specular");
    m_light1EnabledUniformLocation = glGetUniformLocation(m_programID, "u_light1Enabled");

    m_modelMatrixUniformLocation = glGetUniformLocation(m_programID, "u_modelMatrix");
    m_viewMatrixUniformLocation = glGetUniformLocation(m_programID, "u_viewMatrix");
    m_projectionMatrixUniformLocation = glGetUniformLocation(m_programID, "u_projectionMatrix");

    m_lodDitherEnabledUniformLocation = glGetUniformLocation(m_programID, "u_lodDitherEnabled");
    m_lodAlphaEnabledUniformLocation = glGetUniformLocation(m_programID, "u_lodAlphaEnabled");
    m_lodCrossFadePassUniformLocation = glGetUniformLocation(m_programID, "u_lodCrossFadePass");
    m_lodCrossFadeFactorUniformLocation = glGetUniformLocation(m_programID, "u_lodCrossFadeFactor");

    m_objectHighlightStrengthUniformLocation = glGetUniformLocation(m_programID, "u_objectHighlightStrength");

    glCheckError();
}

void OpenGLRenderer::uploadScene(const Scene &scene)
{
    unloadScene();
    for(const Mesh &mesh : scene.meshes())
    {
        m_openGLMeshes.emplace_back(mesh);
    }
    glCheckError();
}

void OpenGLRenderer::updateMesh(Scene::MeshID meshID, const Mesh &mesh)
{
    if (meshID >= m_openGLMeshes.size())
        throw std::out_of_range("OpenGL mesh index out of range");

    OpenGLMesh &openGLMesh = m_openGLMeshes[meshID];
    openGLMesh.clearBuffers();
    openGLMesh.loadMesh(mesh);
}

void OpenGLRenderer::unloadScene()
{
    for(OpenGLMesh &mesh : m_openGLMeshes)
    {
        mesh.clearBuffers();
    }
    m_openGLMeshes.clear();
    glCheckError();
}


void OpenGLRenderer::updateLightUniforms() const
{
    static DirectionalPhongLight light1(glm::vec3(1.0f,-0.0f,1.0f), glm::vec3(0.1f, 0.1f, 0.1f), glm::vec3(0.5f, 0.5f, 0.5f), glm::vec3(1.0f, 1.0f, 1.0f));
    glUniform3fv(m_light1OrientationUniformLocation, 1, glm::value_ptr(light1.orientation)); //With glm, access vector members like this...
    glUniform3fv(m_light1AmbientUniformLocation, 1, glm::value_ptr(light1.ambient));
    glUniform3fv(m_light1DiffuseUniformLocation, 1, glm::value_ptr(light1.diffuse));
    glUniform3fv(m_light1SpecularUniformLocation, 1, glm::value_ptr(light1.specular));
    glUniform1i(m_light1EnabledUniformLocation, light1.enabled); //Check the Khronos documentation on GlUniform https://registry.khronos.org/OpenGL-Refpages/gl4/html/glUniform.xhtml
}

void OpenGLRenderer::updateCameraUniforms(const Scene &scene) const
{
    glUniformMatrix4fv(m_viewMatrixUniformLocation, 1, false, glm::value_ptr(scene.camera().view()));
    glUniformMatrix4fv(m_projectionMatrixUniformLocation, 1, false, glm::value_ptr(scene.camera().perspective()));
}

void OpenGLRenderer::displayScene(const Scene &scene)
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glUseProgram(m_programID);
    updateLightUniforms();
    glCheckError();
    updateCameraUniforms(scene);

    // =========================
    // Temporary object highlight
    // =========================

    constexpr float highlightDuration = 2.0f;
    constexpr float highlightFadeDuration = 0.5f;

    float highlightStrength = 0.0f;

    const ObjectInstance *highlightedObject = nullptr;

    if (m_highlightActive)
    {
        const float elapsed =
            std::chrono::duration<float>(
                std::chrono::steady_clock::now() -
                m_highlightStartTime
            ).count();

        if (elapsed >= highlightDuration ||
            m_highlightedObjectIndex >= scene.objectInstances().size())
        {
            clearObjectHighlight();
        }
        else
        {
            highlightedObject =
                &scene.objectInstances()[m_highlightedObjectIndex];

            highlightStrength = std::min(
                1.0f,
                (highlightDuration - elapsed) /
                highlightFadeDuration
            );
        }
    }

    auto configureAndDraw = [&](const ObjectInstance &objectInstance, bool transparent)
    {
        glUniformMatrix4fv(m_modelMatrixUniformLocation, 1, false,
                           glm::value_ptr(objectInstance.modelMatrix()));

        // Apply highlighting only to the selected object
        glUniform1f(
            m_objectHighlightStrengthUniformLocation,
            &objectInstance == highlightedObject
                ? highlightStrength
                : 0.0f
        );

        const bool dithered = objectInstance.lod()
                           && objectInstance.lod()->type() == LOD::Type::DitheredCrossFade;
        const bool alpha = objectInstance.lod()
                        && objectInstance.lod()->type() == LOD::Type::AlphaCrossFade;

        glUniform1i(m_lodDitherEnabledUniformLocation, dithered);
        glUniform1i(m_lodAlphaEnabledUniformLocation, alpha);

        const float factor = (dithered || alpha)
                           ? objectInstance.crossFadeFactor()
                           : 0.0f;
        glUniform1f(m_lodCrossFadeFactorUniformLocation, factor);

        if (alpha)
        {
            if (factor == 1.0f || factor == 0.0f)
            {
                glDepthMask(GL_TRUE);
                glDisable(GL_BLEND);
            }
            else
            {
                glEnable(GL_BLEND);
                glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
                glDepthMask(GL_FALSE);
            }
        }
        else
        {
            glDisable(GL_BLEND);
            glDepthMask(GL_TRUE);
        }

        if (dithered || alpha)
        {
            if (factor < 1.0f)
            {
                glUniform1i(m_lodCrossFadePassUniformLocation, 0);
                m_openGLMeshes[objectInstance.meshID()].draw();
            }

            if (factor > 0.0f)
            {
                glUniform1i(m_lodCrossFadePassUniformLocation, 1);
                m_openGLMeshes[objectInstance.crossFadeMeshID()].draw();
            }
        }
        else
        {
            glUniform1i(m_lodCrossFadePassUniformLocation, 0);
            m_openGLMeshes[objectInstance.meshID()].draw();
        }

        if (transparent)
            glDepthMask(GL_FALSE);

        if (m_display_normals)
        {
            glColor3f(1.0f, 0.0f, 0.0f);
            const Mesh &mesh = scene.meshes()[objectInstance.meshID()];
            m_openGLMeshes[objectInstance.meshID()].debugDrawNormals(mesh);
        }
    };

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);

    for (const ObjectInstance &objectInstance : scene.objectInstances())
    {
        const bool alpha = objectInstance.lod()
                        && objectInstance.lod()->type() == LOD::Type::AlphaCrossFade;
        if (!alpha)
            configureAndDraw(objectInstance, false);
    }

    std::vector<const ObjectInstance *> alphaObjects;
    alphaObjects.reserve(scene.objectInstances().size());

    for (const ObjectInstance &objectInstance : scene.objectInstances())
    {
        const bool alpha = objectInstance.lod()
                        && objectInstance.lod()->type() == LOD::Type::AlphaCrossFade;
        if (alpha)
            alphaObjects.push_back(&objectInstance);
    }

    const glm::vec3 cameraPosition = scene.camera().position();
    std::sort(alphaObjects.begin(), alphaObjects.end(),
        [&](const ObjectInstance *left, const ObjectInstance *right)
        {
            const float leftDistance = glm::length(cameraPosition - left->translation());
            const float rightDistance = glm::length(cameraPosition - right->translation());
            return leftDistance > rightDistance;
        });

    glDepthMask(GL_FALSE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    for (const ObjectInstance *objectInstance : alphaObjects)
        configureAndDraw(*objectInstance, true);

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

void OpenGLRenderer::toggleDisplayNormals()
{
    m_display_normals = !m_display_normals;
}

void OpenGLRenderer::startObjectHighlight(std::size_t objectIndex)
{
    m_highlightedObjectIndex = objectIndex;

    m_highlightStartTime = std::chrono::steady_clock::now();

    m_highlightActive = true;
}

void OpenGLRenderer::clearObjectHighlight()
{
    m_highlightActive = false;
}
