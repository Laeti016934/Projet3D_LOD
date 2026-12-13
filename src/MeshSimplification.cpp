#include "MeshSimplification.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <glm/geometric.hpp>
#include <limits>
#include <numeric>
#include <queue>
#include <set>
#include <unordered_set>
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
    const double d = - glm::dot(n, point);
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

struct EdgeCandidate
{
    double cost;
    unsigned int a;
    unsigned int b;
    unsigned int versionA;
    unsigned int versionB;
    glm::vec3 position;
};

struct CandidateGreater
{
    bool operator()(const EdgeCandidate &left, const EdgeCandidate &right) const
    {
        return left.cost > right.cost;
    }
};
}

Mesh MeshSimplification::simplify(const Mesh &mesh, float triangleRatio)
{
    if (!std::isfinite(triangleRatio)) triangleRatio = 1.0f;
    triangleRatio = std::clamp(triangleRatio, 0.01f, 1.0f);
    const std::size_t target = std::max<std::size_t>(4,
        static_cast<std::size_t>(mesh.triangles().size() * triangleRatio));
    return simplify(mesh, target);
}

static Mesh simplifyWithHistory(
    const Mesh &mesh, std::size_t targetTriangleCount,
    std::vector<ProgressiveMeshData::Collapse> *collapses)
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

    int trianglesSize = triangles.size();

    std::vector<std::set<unsigned int>> adjacency(vertexCount);
    std::vector<std::unordered_set<std::size_t>> incident(vertexCount);
    std::vector<bool> active(trianglesSize, true);
    std::size_t activeTriangleCount = 0;

    for (std::size_t ti = 0; ti < trianglesSize; ++ti)
    {
        Triangle &triangle = triangles[ti];
        if (triangle.v[0] == triangle.v[1] || triangle.v[0] == triangle.v[2] || triangle.v[1] == triangle.v[2])
        {
            active[ti] = false;
            continue;
        }
        ++activeTriangleCount;
        for (int i = 0; i < 3; ++i)
        {
            const unsigned int a = triangle.v[i];
            const unsigned int b = triangle.v[(i + 1) % 3];
            adjacency[a].insert(b);
            adjacency[b].insert(a);
            incident[a].insert(ti);
        }
    }

    std::vector<unsigned int> versions(vertexCount, 0);
    std::priority_queue<EdgeCandidate, std::vector<EdgeCandidate>, CandidateGreater> candidates;

    auto pushCandidate = [&](unsigned int a, unsigned int b) {
        if (a == b) return;
        if (b < a) std::swap(a, b);
        if (find(static_cast<int>(a)) != static_cast<int>(a) ||
            find(static_cast<int>(b)) != static_cast<int>(b)) return;

        Matrix combined = q[a];
        addMatrix(combined, q[b]);
        glm::vec3 candidate = (positions[a] + positions[b]) * 0.5f;
        solveOptimalPosition(combined, candidate, candidate);
        const double cost = edgeCost(combined, candidate);
        candidates.push({cost, a, b, versions[a], versions[b], candidate});
    };

    for (unsigned int a = 0; a < vertexCount; ++a)
        for (unsigned int b : adjacency[a])
            if (a < b) pushCandidate(a, b);

    while (activeTriangleCount > targetTriangleCount && !candidates.empty())
    {
        EdgeCandidate candidate;
        bool valid = false;
        while (!candidates.empty())
        {
            candidate = candidates.top();
            candidates.pop();
            if (candidate.a == candidate.b) continue;
            const int rootA = find(static_cast<int>(candidate.a));
            const int rootB = find(static_cast<int>(candidate.b));
            if (rootA == static_cast<int>(candidate.a) &&
                rootB == static_cast<int>(candidate.b) &&
                adjacency[candidate.a].count(candidate.b) > 0 &&
                candidate.versionA == versions[candidate.a] &&
                candidate.versionB == versions[candidate.b])
            {
                valid = true;
                break;
            }
        }
        if (!valid) break;

        const unsigned int a = candidate.a;
        const unsigned int b = candidate.b;

        const glm::vec3 previousKeptPosition = positions[a];
        addMatrix(q[a], q[b]);
        positions[a] = candidate.position;

        const std::set<unsigned int> neighborsB = adjacency[b];
        std::unordered_set<std::size_t> affected = incident[a];
        affected.insert(incident[b].begin(), incident[b].end());

        adjacency[a].erase(b);
        adjacency[b].erase(a);
        for (unsigned int n : neighborsB)
        {
            if (n == a) continue;
            adjacency[b].erase(n);
            adjacency[n].erase(b);
            adjacency[n].insert(a);
            adjacency[a].insert(n);
        }
        adjacency[b].clear();

        ++versions[a];
        ++versions[b];
        parent[b] = a;

        for (unsigned int n : adjacency[a])
            pushCandidate(a, n);

        for (std::size_t ti : affected)
        {
            if (!active[ti]) continue;

            Triangle &triangle = triangles[ti];
            const unsigned int oldVertices[3] = {triangle.v[0], triangle.v[1], triangle.v[2]};
            for (unsigned int oldVertex : oldVertices)
                incident[oldVertex].erase(ti);

            for (unsigned int &v : triangle.v)
                v = static_cast<unsigned int>(find(static_cast<int>(v)));

            if (triangle.v[0] == triangle.v[1] ||
                triangle.v[0] == triangle.v[2] ||
                triangle.v[1] == triangle.v[2])
            {
                active[ti] = false;
                --activeTriangleCount;
                continue;
            }

            incident[triangle.v[0]].insert(ti);
            incident[triangle.v[1]].insert(ti);
            incident[triangle.v[2]].insert(ti);
        }

        if (collapses != nullptr)
        {
            collapses->push_back({
                a, b, previousKeptPosition, candidate.position, activeTriangleCount
            });
        }
    }

    if (collapses != nullptr)
        return Mesh();

    std::vector<bool> used(vertexCount, false);
    for (std::size_t ti = 0; ti < trianglesSize; ++ti)
    {
        if (!active[ti]) continue;
        for (unsigned int i = 0; i < 3; ++i)
            used[find(static_cast<int>(triangles[ti].v[i]))] = true;
    }

    std::vector<unsigned int> remap(vertexCount, 0);
    std::vector<glm::vec3> compactPositions;
    compactPositions.reserve(vertexCount);
    for (std::size_t i = 0; i < vertexCount; ++i)
    {
        const unsigned int root = static_cast<unsigned int>(find(static_cast<int>(i)));
        if (used[root])
        {
            remap[root] = static_cast<unsigned int>(compactPositions.size());
            compactPositions.push_back(positions[root]);
            used[root] = false;
        }
    }

    std::vector<Triangle> compactTriangles;
    compactTriangles.reserve(activeTriangleCount);
    for (std::size_t ti = 0; ti < trianglesSize; ++ti)
    {
        if (!active[ti]) continue;
        Triangle triangle = triangles[ti];
        for (unsigned int i = 0; i < 3; ++i)
            triangle.v[i] = remap[find(static_cast<int>(triangle.v[i]))];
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

Mesh MeshSimplification::simplify(const Mesh &mesh, std::size_t targetTriangleCount)
{
    return simplifyWithHistory(mesh, targetTriangleCount, nullptr);
}

ProgressiveMeshData MeshSimplification::buildProgressive(
    const Mesh &mesh, float maximumReduction)
{
    if (!std::isfinite(maximumReduction))
        maximumReduction = 0.0f;
    maximumReduction = std::clamp(maximumReduction, 0.0f, 0.99f);

    ProgressiveMeshData progressive;
    progressive.m_baseMesh = mesh;
    const std::size_t targetTriangleCount = std::max<std::size_t>(
        4, static_cast<std::size_t>(
               mesh.triangles().size() * (1.0f - maximumReduction)));
    simplifyWithHistory(mesh, targetTriangleCount, &progressive.m_collapses);
    return progressive;
}

std::size_t ProgressiveMeshData::collapseCountAtReduction(float reduction) const
{
    if (!std::isfinite(reduction))
        reduction = 0.0f;
    reduction = std::clamp(reduction, 0.0f, 0.99f);

    if (reduction == 0.0f || m_baseMesh.triangles().empty())
        return 0;

    const std::size_t targetTriangleCount = std::max<std::size_t>(
        4, static_cast<std::size_t>(
               m_baseMesh.triangles().size() * (1.0f - reduction)));
    const auto collapse = std::lower_bound(
        m_collapses.begin(), m_collapses.end(), targetTriangleCount,
        [](const Collapse &candidate, std::size_t target) {
            return candidate.triangleCount > target;
        });
    return static_cast<std::size_t>(collapse - m_collapses.begin());
}

std::size_t ProgressiveMeshData::collapseCount() const noexcept
{
    return m_collapses.size();
}

Mesh ProgressiveMeshData::meshAtReduction(float reduction)
{
    const std::size_t collapseCount = collapseCountAtReduction(reduction);
    if (collapseCount == 0)
    {
        if (!m_stateInitialized)
        {
            m_workingParents.resize(m_baseMesh.positions().size());
            std::iota(m_workingParents.begin(), m_workingParents.end(), 0);
            m_workingPositions = m_baseMesh.positions();
            m_stateInitialized = true;
        }
    }

    if (!m_stateInitialized)
    {
        m_workingParents.resize(m_baseMesh.positions().size());
        std::iota(m_workingParents.begin(), m_workingParents.end(), 0);
        m_workingPositions = m_baseMesh.positions();
        m_stateInitialized = true;
    }

    while (m_currentCollapseCount < collapseCount)
    {
        const Collapse &collapse = m_collapses[m_currentCollapseCount];
        m_workingPositions[collapse.keptVertex] = collapse.position;
        m_workingParents[collapse.removedVertex] = collapse.keptVertex;
        ++m_currentCollapseCount;
    }
    while (m_currentCollapseCount > collapseCount)
    {
        const Collapse &collapse = m_collapses[m_currentCollapseCount - 1];
        m_workingParents[collapse.removedVertex] = collapse.removedVertex;
        m_workingPositions[collapse.keptVertex] = collapse.previousKeptPosition;
        --m_currentCollapseCount;
    }

    auto find = [this](unsigned int vertex) {
        unsigned int root = vertex;
        while (m_workingParents[root] != root)
            root = m_workingParents[root];
        return root;
    };

    std::vector<bool> used(m_workingPositions.size(), false);
    std::vector<Triangle> collapsedTriangles;
    collapsedTriangles.reserve(m_baseMesh.triangles().size());
    for (const Triangle &source : m_baseMesh.triangles())
    {
        const unsigned int a = find(source.v[0]);
        const unsigned int b = find(source.v[1]);
        const unsigned int c = find(source.v[2]);
        if (a == b || a == c || b == c)
            continue;

        collapsedTriangles.emplace_back(a, b, c);
        used[a] = true;
        used[b] = true;
        used[c] = true;
    }

    std::vector<unsigned int> remap(m_workingPositions.size(),
                                    std::numeric_limits<unsigned int>::max());
    std::vector<glm::vec3> compactPositions;
    compactPositions.reserve(m_workingPositions.size());
    for (unsigned int i = 0; i < m_workingPositions.size(); ++i)
    {
        if (used[i] && find(i) == i)
        {
            remap[i] = static_cast<unsigned int>(compactPositions.size());
            compactPositions.push_back(m_workingPositions[i]);
        }
    }

    for (Triangle &triangle : collapsedTriangles)
    {
        for (unsigned int corner = 0; corner < 3; ++corner)
            triangle.v[corner] = remap[triangle.v[corner]];
    }

    std::vector<glm::vec3> normals(compactPositions.size(), glm::vec3(0.0f));
    for (const Triangle &triangle : collapsedTriangles)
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
        if (glm::length(normal) > 1e-12f)
            normal = glm::normalize(normal);

    return Mesh(compactPositions, normals, collapsedTriangles);
}
