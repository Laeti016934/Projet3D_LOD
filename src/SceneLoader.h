#pragma once

#include <string>
#include <glm/glm.hpp>

#include "scene.h"

class SceneLoader
{
public:

    static bool loadObject(
        const std::string &filename,
        Scene &scene,
        const glm::vec3 &position = glm::vec3(0.0f),
        const glm::vec3 &scale = glm::vec3(1.0f),
        const glm::vec3 &rotation = glm::vec3(0.0f)
    );

    // Import a 3D scene using Assimp
    static bool loadScene(
        const std::string &filename,
        Scene &scene
    );
};