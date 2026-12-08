#pragma once

#include <cstddef>
#include <glm/glm.hpp>

class Scene;

struct RayHit
{
    std::size_t objectIndex = 0;
    std::size_t triangleIndex = 0;
    float distance = 0.0f;
    glm::vec3 position = glm::vec3(0.0f);
};

class RayTracingRenderer
{
public:
    RayTracingRenderer();

    bool raycast(const Scene &scene,
                 int mouseX,
                 int mouseY,
                 unsigned int viewportWidth,
                 unsigned int viewportHeight,
                 RayHit &hit) const;
};
