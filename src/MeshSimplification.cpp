#include "MeshSimplification.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <limits>
#include <set>
#include <vector>

namespace
{
using Matrix = std::array<double, 16>;

Matrix zeroMatrix()
{
    return Matrix{};
}

Matrix planeMatrix(const glm::vec3 &point, const glm::vec3 &normal)
{
    const glm::vec3 n = glm::normalize(normal);
    const double a = n.x, b = n.y, c = n.z;
    const double d = -(a * point.x + b * point.y + c * point.z);
    Matrix q{};
    const double values[4] = {a, b, c, d};
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j)
            q[i * 4 + j] = values[i] * values[j];
    return q;
}

void addMatrix(Matrix &a, const Matrix &b)
{
    for (std::size_t i = 0; i < a.size(); ++i)
        a[i] += b[i];
}

bool solveOptimalPosition(const Matrix &q, const glm::vec3 &fallback,
                          glm::vec3 &position)
{
    double a[3][4] = {
        {q[0], q[1], q[2], -q[3]},
        {q[4], q[5], q[6], -q[7]},
        {q[8], q[9], q[10], -q[11]}
    };

    for (int col = 0; col < 3; ++col)
    {
        int pivot = col;
        for (int row = col + 1; row < 3; ++row)
            if (std::abs(a[row][col]) > std::abs(a[pivot][col])) pivot = row;
        if (std::abs(a[pivot][col]) < 1e-12) return false;
        if (pivot != col) std::swap(a[pivot], a[col]);

        const double scale = a[col][col];
        for (int j = col; j < 4; ++j) a[col][j] /= scale;
        for (int row = 0; row < 3; ++row)
        {
            if (row == col) continue;
            const double factor = a[row][col];
            for (int j = col; j < 4; ++j) a[row][j] -= factor * a[col][j];
        }
    }

    position = glm::vec3(static_cast<float>(a[0][3]),
                         static_cast<float>(a[1][3]),
                         static_cast<float>(a[2][3]));
    if (!std::isfinite(position.x) || !std::isfinite(position.y) || !std::isfinite(position.z))
    {
        position = fallback;
        return false;
    }
    return true;
}

double edgeCost(const Matrix &q, const glm::vec3 &position)
{
    const double x = position.x, y = position.y, z = position.z;
    const double v[4] = {x, y, z, 1.0};
    double cost = 0.0;
    for (int i = 0; i < 4; ++i)
        for (int j = 0; j < 4; ++j)
            cost += v[i] * q[i * 4 + j] * v[j];
    return cost;
}
}

Mesh MeshSimplification::simplify(const Mesh &mesh, float triangleRatio)
{
    if (!std::isfinite(triangleRatio)) triangleRatio = 1.0f;
    triangleRatio = std::clamp(triangleRatio, 0.01f, 1.0f);
    const std::size_t target = std::max<std::size_t>(4,
        static_cast<std::size_t>(mesh.triangles().size() * triangleRatio));
    return simplify(mesh, target);
}

Mesh MeshSimplification::simplify(const Mesh &mesh, std::size_t targetTriangleCount)
{
    if (mesh.triangles().size() <= targetTriangleCount)
        return Mesh(mesh.positions(), mesh.normals(), mesh.triangles());

    std::vector<glm::vec3> positions = mesh.positions();
    std::vector<Triangle> triangles = mesh.triangles();
    const std::size_t vertexCount = positions.size();
    std::vector<int> parent(vertexCount);
    for (std::size_t i = 0; i < vertexCount; ++i) parent[i] = static_cast<int>(i);

    std::vector<Matrix> q(vertexCount, zeroMatrix());
    for (const Triangle &triangle : triangles)
    {
        const glm::vec3 &p0 = positions[triangle.v[0]];
        const glm::vec3 &p1 = positions[triangle.v[1]];
        const glm::vec3 &p2 = positions[triangle.v[2]];
        glm::vec3 normal = glm::cross(p1 - p0, p2 - p0);
        if (glm::length(normal) > 1e-12f)
        {
            normal = glm::normalize(normal);
            const Matrix plane = planeMatrix(p0, normal);
            addMatrix(q[triangle.v[0]], plane);
            addMatrix(q[triangle.v[1]], plane);
            addMatrix(q[triangle.v[2]], plane);
        }
    }

    std::function<int(int)> find = [&](int index) {
        int root = index;
        while (parent[root] != root) root = parent[root];
        while (parent[index] != index)
        {
            int next = parent[index];
            parent[index] = root;
            index = next;
        }
        return root;
    };

    while (triangles.size() > targetTriangleCount)
    {
        std::set<std::pair<unsigned int, unsigned int>> edges;
        for (Triangle &triangle : triangles)
        {
            for (int i = 0; i < 3; ++i)
            {
                unsigned int a = find(triangle.v[i]);
                unsigned int b = find(triangle.v[(i + 1) % 3]);
                triangle.v[i] = a;
                triangle.v[(i + 1) % 3] = b;
                if (a != b)
                    edges.emplace(std::min(a, b), std::max(a, b));
            }
        }

        std::vector<Triangle> filtered;
        filtered.reserve(triangles.size());
        for (const Triangle &triangle : triangles)
        {
            if (triangle.v[0] != triangle.v[1] &&
                triangle.v[0] != triangle.v[2] &&
                triangle.v[1] != triangle.v[2])
                filtered.push_back(triangle);
        }
        triangles.swap(filtered);

        if (triangles.size() <= targetTriangleCount || edges.empty()) break;

        double bestCost = std::numeric_limits<double>::infinity();
        unsigned int bestA = 0, bestB = 0;
        glm::vec3 bestPosition(0.0f);

        for (const auto &edge : edges)
        {
            const unsigned int a = edge.first;
            const unsigned int b = edge.second;
            Matrix combined = q[a];
            addMatrix(combined, q[b]);
            glm::vec3 candidate = (positions[a] + positions[b]) * 0.5f;
            solveOptimalPosition(combined, candidate, candidate);
            const double cost = edgeCost(combined, candidate);
            if (cost < bestCost)
            {
                bestCost = cost;
                bestA = a;
                bestB = b;
                bestPosition = candidate;
            }
        }

        addMatrix(q[bestA], q[bestB]);
        positions[bestA] = bestPosition;
        parent[bestB] = bestA;

        for (Triangle &triangle : triangles)
            for (unsigned int i = 0; i < 3; ++i)
                if (find(triangle.v[i]) == static_cast<int>(bestB)) triangle.v[i] = bestA;

        std::vector<Triangle> nonDegenerate;
        nonDegenerate.reserve(triangles.size());
        for (const Triangle &triangle : triangles)
        {
            if (triangle.v[0] != triangle.v[1] &&
                triangle.v[0] != triangle.v[2] &&
                triangle.v[1] != triangle.v[2])
                nonDegenerate.push_back(triangle);
        }
        triangles.swap(nonDegenerate);
    }

    std::vector<bool> used(vertexCount, false);
    for (const Triangle &triangle : triangles)
        for (unsigned int i = 0; i < 3; ++i)
            used[find(triangle.v[i])] = true;

    std::vector<unsigned int> remap(vertexCount, 0);
    std::vector<glm::vec3> compactPositions;
    compactPositions.reserve(vertexCount);
    for (std::size_t i = 0; i < vertexCount; ++i)
    {
        const unsigned int root = find(static_cast<int>(i));
        if (used[root])
        {
            remap[root] = static_cast<unsigned int>(compactPositions.size());
            compactPositions.push_back(positions[root]);
            used[root] = false;
        }
    }

    std::vector<Triangle> compactTriangles;
    compactTriangles.reserve(triangles.size());
    for (Triangle triangle : triangles)
    {
        for (unsigned int i = 0; i < 3; ++i)
            triangle.v[i] = remap[find(triangle.v[i])];
        if (triangle.v[0] != triangle.v[1] && triangle.v[0] != triangle.v[2] && triangle.v[1] != triangle.v[2])
            compactTriangles.push_back(triangle);
    }

    std::vector<glm::vec3> normals(compactPositions.size(), glm::vec3(0.0f));
    for (const Triangle &triangle : compactTriangles)
    {
        const glm::vec3 &p0 = compactPositions[triangle.v[0]];
        const glm::vec3 &p1 = compactPositions[triangle.v[1]];
        const glm::vec3 &p2 = compactPositions[triangle.v[2]];
        glm::vec3 normal = glm::cross(p1 - p0, p2 - p0);
        if (glm::length(normal) > 1e-12f)
        {
            normal = glm::normalize(normal);
            normals[triangle.v[0]] += normal;
            normals[triangle.v[1]] += normal;
            normals[triangle.v[2]] += normal;
        }
    }
    for (glm::vec3 &normal : normals)
        if (glm::length(normal) > 1e-12f) normal = glm::normalize(normal);

    return Mesh(compactPositions, normals, compactTriangles);
}
