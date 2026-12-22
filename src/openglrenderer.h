#pragma once

#include <GL/glew.h>
#include <GL/glut.h>
#include <chrono>
#include <cstddef>

#include "openglmesh.h"
#include "scene.h"

class OpenGLRenderer
{
public:
    OpenGLRenderer();
    ~OpenGLRenderer();

    void initialize();

    void uploadScene(const Scene &scene);
    void updateMesh(Scene::MeshID meshID, const Mesh &mesh);
    void unloadScene();

    void updateLightUniforms() const;
    void updateCameraUniforms(const Scene &scene) const;
    void displayScene(const Scene &scene);

    void toggleDisplayNormals();

    void startObjectHighlight(std::size_t objectIndex);
    void clearObjectHighlight();

    std::vector<OpenGLMesh> m_openGLMeshes;

    GLuint m_programID;
    GLuint m_computeProgramID;
    GLuint m_modelMatrixUniformLocation, m_viewMatrixUniformLocation, m_projectionMatrixUniformLocation;

    //Global uniform locations for lights
    GLuint m_light1OrientationUniformLocation;
    GLuint m_light1AmbientUniformLocation;
    GLuint m_light1DiffuseUniformLocation;
    GLuint m_light1SpecularUniformLocation;
    GLuint m_light1EnabledUniformLocation;

    //Global buffer IDs for the triangle to draw
    GLuint m_positionBuffer, m_normalBuffer; //For 3.1 and 3.2
    GLuint m_elementBuffer; //For 3.2

    bool m_display_normals;

    unsigned int m_screenWidth;
    unsigned int m_screenHeight;

private:

    void fetchUniformLocations();

    GLuint m_lodDitherEnabledUniformLocation;
    GLuint m_lodCrossFadeFactorUniformLocation;
    GLuint m_lodAlphaEnabledUniformLocation;
    GLuint m_lodCrossFadePassUniformLocation;

    // Temporary object highlight
    bool m_highlightActive = false;
    std::size_t m_highlightedObjectIndex = 0;
    std::chrono::steady_clock::time_point m_highlightStartTime;
    GLint m_objectHighlightStrengthUniformLocation = -1;
};
