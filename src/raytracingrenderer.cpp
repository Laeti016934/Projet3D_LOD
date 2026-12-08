#include "raytracingrenderer.h"

#include "scene.h"
#include "mesh.h"
#include "objectinstance.h"

#include <glm/gtc/matrix_inverse.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <limits>
#include <cmath>

RayTracingRenderer::RayTracingRenderer() = default;

bool RayTracingRenderer::raycast(const Scene &scene,
                                 int mouseX,
                                 int mouseY,
                                 unsigned int viewportWidth,
                                 unsigned int viewportHeight,
                                 RayHit &hit) const
{
    if (viewportWidth == 0 || viewportHeight == 0)
        return false;

    const glm::mat4 projection = scene.camera().perspective();
    const glm::mat4 view = scene.camera().view();
    const glm::mat4 inverseViewProjection = glm::inverse(projection * view);

    const float ndcX = (2.0f * mouseX / static_cast<float>(viewportWidth)) - 1.0f;
    const float ndcY = 1.0f - (2.0f * mouseY / static_cast<float>(viewportHeight));

    const glm::vec4 nearPoint = inverseViewProjection * glm::vec4(ndcX, ndcY, -1.0f, 1.0f);
    const glm::vec4 farPoint = inverseViewProjection * glm::vec4(ndcX, ndcY, 1.0f, 1.0f);

    const glm::vec3 rayOrigin = glm::vec3(nearPoint) / nearPoint.w;
    const glm::vec3 rayEnd = glm::vec3(farPoint) / farPoint.w;
    const glm::vec3 rayDirection = glm::normalize(rayEnd - rayOrigin);

    float closestDistance = std::numeric_limits<float>::max();
    bool found = false;

    for (std::size_t objectIndex = 0; objectIndex < scene.objectInstances().size(); ++objectIndex)
    {
        const ObjectInstance &object = scene.objectInstance(static_cast<uint32_t>(objectIndex));
        const Mesh &mesh = scene.mesh(object.meshID());
        const glm::mat4 inverseModel = glm::inverse(object.modelMatrix());

        const glm::vec3 localOrigin = glm::vec3(inverseModel * glm::vec4(rayOrigin, 1.0f));
        const glm::vec3 localDirection = glm::normalize(glm::vec3(inverseModel * glm::vec4(rayDirection, 0.0f)));

        for (std::size_t triangleIndex = 0; triangleIndex < mesh.triangles().size(); ++triangleIndex)
        {
            const Triangle &triangle = mesh.triangles()[triangleIndex];
            const glm::vec3 a = mesh.positions()[triangle[0]];
            const glm::vec3 b = mesh.positions()[triangle[1]];
            const glm::vec3 c = mesh.positions()[triangle[2]];

            const glm::vec3 edge1 = b - a;
            const glm::vec3 edge2 = c - a;
            const glm::vec3 p = glm::cross(localDirection, edge2);
            const float determinant = glm::dot(edge1, p);

            if (std::abs(determinant) < 1e-7f)
                continue;

            const float inverseDeterminant = 1.0f / determinant;
            const glm::vec3 s = localOrigin - a;
            const float u = inverseDeterminant * glm::dot(s, p);
            if (u < 0.0f || u > 1.0f)
                continue;

            const glm::vec3 q = glm::cross(s, edge1);
            const float v = inverseDeterminant * glm::dot(localDirection, q);
            if (v < 0.0f || u + v > 1.0f)
                continue;

            float localDistance = inverseDeterminant * glm::dot(edge2, q);
            if (localDistance <= 1e-5f)
                continue;

            const glm::vec3 worldPosition = glm::vec3(object.modelMatrix() * glm::vec4(a + u * edge1 + v * edge2, 1.0f));
            const float worldDistance = glm::length(worldPosition - rayOrigin);

            if (worldDistance < closestDistance)
            {
                closestDistance = worldDistance;
                hit.objectIndex = objectIndex;
                hit.triangleIndex = triangleIndex;
                hit.distance = worldDistance;
                hit.position = worldPosition;
                found = true;
            }
        }
    }

    return found;
}
