#pragma once

#include <cstddef>

#include "mesh.h"

class MeshSimplification
{
public:
    static Mesh simplify(const Mesh &mesh, std::size_t targetTriangleCount);
    static Mesh simplify(const Mesh &mesh, float triangleRatio);
};
