#include "openglrenderer.h"
#include "light.h"
#include "shader.h"
#include "LOD.h"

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
    //Clear the screen
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // Use our shaders
    glUseProgram(m_programID);

    // Update all uniforms from the last frame
    updateLightUniforms();

    glCheckError();
    updateCameraUniforms(scene);

    //Lien à faire entre le VAO du maillage et l'objet
    for(const ObjectInstance &objectInstance : scene.objectInstances())
    {
        glUniformMatrix4fv(m_modelMatrixUniformLocation, 1, false,
                           glm::value_ptr(objectInstance.modelMatrix()));

        const bool dithered = objectInstance.lod() && objectInstance.lod()->type() == LOD::Type::DitheredCrossFade;
        const bool alpha = objectInstance.lod() && objectInstance.lod()->type() == LOD::Type::AlphaCrossFade;

        glUniform1i(m_lodDitherEnabledUniformLocation, dithered);
        glUniform1i(m_lodAlphaEnabledUniformLocation, alpha);

        const float factor = (dithered || alpha)
                           ? objectInstance.crossFadeFactor()
                           : 0.0f;
        glUniform1f(m_lodCrossFadeFactorUniformLocation, factor);

        if (alpha)
        {
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glDepthMask(GL_FALSE);
        }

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

        if (factor >= 1.0f && !dithered && !alpha)
        {
            glUniform1i(m_lodCrossFadePassUniformLocation, 0);
            m_openGLMeshes[objectInstance.meshID()].draw();
        }

        if (alpha)
        {
            glDepthMask(GL_TRUE);
            glDisable(GL_BLEND);
        }

        if(m_display_normals)
        {
            glColor3f(1.,0.,0.);
            const Mesh &mesh = scene.meshes()[objectInstance.meshID()];
            m_openGLMeshes[objectInstance.meshID()].debugDrawNormals(mesh);
        }
    }

    // Les objets alpha doivent être rendus après les objets opaques :
    // ils testent le depth buffer, mais n'écrivent pas dedans.
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);

    auto drawObject = [&](const ObjectInstance &objectInstance)
    {
        glUniformMatrix4fv(m_modelMatrixUniformLocation, 1, false,
                           glm::value_ptr(objectInstance.modelMatrix()));

        const bool dithered = objectInstance.lod() && objectInstance.lod()->type() == LOD::Type::DitheredCrossFade;
        const bool alpha = objectInstance.lod() && objectInstance.lod()->type() == LOD::Type::AlphaCrossFade;

        glUniform1i(m_lodDitherEnabledUniformLocation, dithered);
        glUniform1i(m_lodAlphaEnabledUniformLocation, alpha);

        const float factor = (dithered || alpha)
                           ? objectInstance.crossFadeFactor()
                           : 0.0f;
        glUniform1f(m_lodCrossFadeFactorUniformLocation, factor);

        glDepthMask(alpha ? GL_FALSE : GL_TRUE);
        if (alpha)
        {
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        }
        else
        {
            glDisable(GL_BLEND);
        }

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

        if (factor >= 1.0f && !dithered && !alpha)
        {
            glUniform1i(m_lodCrossFadePassUniformLocation, 0);
            m_openGLMeshes[objectInstance.meshID()].draw();
        }

        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);

        if(m_display_normals)
        {
            glColor3f(1.,0.,0.);
            const Mesh &mesh = scene.meshes()[objectInstance.meshID()];
            m_openGLMeshes[objectInstance.meshID()].debugDrawNormals(mesh);
        }
    };

    // Premier passage : objets opaques et objets au dithering.
    for(const ObjectInstance &objectInstance : scene.objectInstances())
    {
        const bool alpha = objectInstance.lod() && objectInstance.lod()->type() == LOD::Type::AlphaCrossFade;
        if (!alpha)
            drawObject(objectInstance);
    }

    // Second passage : objets alpha uniquement.
    for(const ObjectInstance &objectInstance : scene.objectInstances())
    {
        const bool alpha = objectInstance.lod() && objectInstance.lod()->type() == LOD::Type::AlphaCrossFade;
        if (alpha)
            drawObject(objectInstance);
    }
}

void OpenGLRenderer::toggleDisplayNormals()
{
    m_display_normals = !m_display_normals;
}


