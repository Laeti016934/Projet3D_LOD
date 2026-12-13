#pragma once

#include <cstddef>
#include <vector>

#include "mesh.h"

class ProgressiveMeshData
{
public:
    struct Collapse
    {
        unsigned int keptVertex;
        unsigned int removedVertex;
        glm::vec3 previousKeptPosition;
        glm::vec3 position;
        std::size_t triangleCount;
    };

    Mesh meshAtReduction(float reduction);
    std::size_t collapseCountAtReduction(float reduction) const;
    std::size_t collapseCount() const noexcept;

private:
    friend class MeshSimplification;

    Mesh m_baseMesh;
    std::vector<Collapse> m_collapses;
    std::vector<unsigned int> m_workingParents;
    std::vector<glm::vec3> m_workingPositions;
    std::size_t m_currentCollapseCount = 0;
    bool m_stateInitialized = false;
};

class MeshSimplification
{
public:
    static Mesh simplify(const Mesh &mesh, std::size_t targetTriangleCount);
    static Mesh simplify(const Mesh &mesh, float triangleRatio);
    static ProgressiveMeshData buildProgressive(
        const Mesh &mesh, float maximumReduction = 0.99f);
};
