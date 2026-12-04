#include "LOD.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

LOD::LOD(Mesh baseMesh, MeshID baseMeshID, Type type, float crossFadeRange)
    : m_type(type), m_crossFadeRange(std::max(0.0f, crossFadeRange))
{
    m_levels.reserve(1);
    m_levels.push_back({
        0.0f,
        std::move(baseMesh),
        baseMeshID
    });
}

LOD::~LOD() = default;

void LOD::addLevel(float minDistance, Mesh mesh, MeshID meshID)
{
    if (!std::isfinite(minDistance) || minDistance < 0.0f)
        throw std::invalid_argument("LOD minDistance must be finite and positive");

    Level level{minDistance, std::move(mesh), meshID};

    const auto position = std::upper_bound(
        m_levels.begin(), m_levels.end(), level,
        [](const Level &left, const Level &right) {
            return left.minDistance < right.minDistance;
        });

    m_levels.insert(position, std::move(level));
}

void LOD::reserveLevels(std::size_t count)
{
    m_levels.reserve(count);
}

void LOD::clearLevels()
{
    m_levels.clear();
}

void LOD::setType(Type type)
{
    m_type = type;
}

void LOD::setCrossFadeRange(float range)
{
    m_crossFadeRange = std::max(0.0f, range);
}

LOD::Type LOD::type() const noexcept
{
    return m_type;
}

std::size_t LOD::levelCount() const noexcept
{
    return m_levels.size();
}

const LOD::Level &LOD::level(std::size_t index) const
{
    if (index >= m_levels.size())
        throw std::out_of_range("LOD level index out of range");
    return m_levels[index];
}

LOD::Selection LOD::select(const glm::vec3 &cameraPosition,
                           const glm::vec3 &objectPosition) const
{
    Selection selection{0, 0, 0.0f};
    if (m_levels.empty())
        return selection;

    const float distance = glm::length(cameraPosition - objectPosition);

    for (std::size_t i = 0; i < m_levels.size(); ++i)
    {
        if (distance >= m_levels[i].minDistance)
            selection.levelIndex = i;
        else
            break;
    }

    selection.crossFadeLevelIndex = selection.levelIndex;

    if ((m_type == Type::AlphaCrossFade || m_type == Type::DitheredCrossFade || m_type == Type::Continuous) && selection.levelIndex + 1 < m_levels.size())
    {
        const float boundary = m_levels[selection.levelIndex + 1].minDistance;
        const float lower = std::max(0.0f, boundary - m_crossFadeRange);
        const float upper = boundary + m_crossFadeRange;
        selection.crossFadeLevelIndex = selection.levelIndex + 1;
        selection.crossFadeFactor =
            std::clamp((distance - lower) / std::max(upper - lower, 0.0001f),
                       0.0f, 1.0f);
    }

    return selection;
}

const Mesh &LOD::meshAt(const glm::vec3 &cameraPosition,
                        const glm::vec3 &objectPosition) const
{
    if (m_levels.empty())
        throw std::runtime_error("LOD has no level");

    return m_levels[select(cameraPosition, objectPosition).levelIndex].mesh;
}