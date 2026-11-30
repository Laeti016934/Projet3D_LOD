#include "LOD.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <stdexcept>

LOD::LOD(ObjectInstance baseObject, Type type, float crossFadeRange): m_type(type), m_crossFadeRange(std::max(0.0f, crossFadeRange))
{
    m_levels.reserve(1);
    m_levels.push_back({std::numeric_limits<float>::infinity(), std::move(baseObject)});
}

LOD::~LOD() = default;

void LOD::addLevel(float maxDistance, ObjectInstance object)
{
    if (!std::isfinite(maxDistance) || maxDistance < 0.0f)
        throw std::invalid_argument("LOD maxDistance must be a finite positive value");

    Level level{maxDistance, std::move(object)};
    const auto position = std::upper_bound(m_levels.begin(), m_levels.end(), level, [](const Level &element, const Level &value) {
        return element.maxDistance < value.maxDistance;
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

LOD::Selection LOD::select(const glm::vec3 &cameraPosition) const
{
    Selection selection{0, 0, 0.0f};
    if (m_levels.empty())
        return selection;

    const float distance = glm::length(cameraPosition - m_levels.front().object.translation());

    for (std::size_t i = 0; i < m_levels.size(); ++i)
    {
        selection.levelIndex = i;
        if (distance <= m_levels[i].maxDistance)
            break;
    }

    selection.crossFadeLevelIndex = selection.levelIndex;

    if (m_type == Type::CrossFade && selection.levelIndex + 1 < m_levels.size())
    {
        const float boundary = m_levels[selection.levelIndex].maxDistance;
        const float lower = std::max(0.0f, boundary - m_crossFadeRange);
        const float upper = boundary + m_crossFadeRange;

        if (distance > lower)
        {
            selection.crossFadeLevelIndex = selection.levelIndex + 1;
            selection.crossFadeFactor =
                std::clamp((distance - lower) / std::max(upper - lower, 0.0001f),
                           0.0f, 1.0f);
        }
    }
    else if (m_type == Type::Continuous && selection.levelIndex + 1 < m_levels.size())
    {
        const float boundary = m_levels[selection.levelIndex].maxDistance;
        const float lower = std::max(0.0f, boundary - m_crossFadeRange);
        const float upper = boundary + m_crossFadeRange;

        selection.crossFadeLevelIndex = selection.levelIndex + 1;
        selection.crossFadeFactor =
            std::clamp((distance - lower) / std::max(upper - lower, 0.0001f),
                       0.0f, 1.0f);
    }

    return selection;
}

const ObjectInstance &LOD::objectAt(const glm::vec3 &cameraPosition) const
{
    if (m_levels.empty())
        throw std::runtime_error("LOD has no level");

    const Selection selection = select(cameraPosition);
    return m_levels[selection.levelIndex].object;
}

LOD::Level &LOD::mutableLevel(std::size_t index)
{
    if (index >= m_levels.size())
        throw std::out_of_range("LOD level index out of range");
    return m_levels[index];
}