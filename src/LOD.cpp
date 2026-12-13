#include "LOD.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

LOD::LOD(Mesh baseMesh, MeshID baseMeshID, Type type, float crossFadeRange)
    : m_type(type),
      m_crossFadeRange(std::max(0.0f, crossFadeRange)),
      m_continuousMinDistance(20.0f),
      m_continuousMaxDistance(80.0f),
      m_manualProgressEnabled(false),
      m_manualProgress(0.0f),
      m_continuousReductionPercent(-1)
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

void LOD::setContinuousRange(float minDistance, float maxDistance)
{
    if (!std::isfinite(minDistance) || !std::isfinite(maxDistance) ||
        minDistance < 0.0f || maxDistance <= minDistance)
        throw std::invalid_argument("LOD continuous range must be finite and increasing");

    m_continuousMinDistance = minDistance;
    m_continuousMaxDistance = maxDistance;
}

void LOD::setManualProgress(bool enabled, float progress)
{
    m_manualProgressEnabled = enabled;
    m_manualProgress = std::isfinite(progress)
        ? std::clamp(progress, 0.0f, 1.0f)
        : 0.0f;
}

int LOD::continuousReductionPercent(const glm::vec3 &cameraPosition,
                                    const glm::vec3 &objectPosition) const
{
    const float progress = m_manualProgressEnabled
        ? m_manualProgress
        : std::clamp(
            (glm::length(cameraPosition - objectPosition) - m_continuousMinDistance) /
                (m_continuousMaxDistance - m_continuousMinDistance),
            0.0f, 1.0f);
    return static_cast<int>(std::round(progress * 99.0f));
}

bool LOD::continuousMeshNeedsUpdate(int reductionPercent) const noexcept
{
    return m_continuousReductionPercent != reductionPercent;
}

void LOD::setProgressiveMesh(ProgressiveMeshData progressiveMesh)
{
    m_progressiveMesh = std::move(progressiveMesh);
    m_continuousReductionPercent = -1;
}

const Mesh &LOD::updateContinuousMesh(int reductionPercent)
{
    if (m_type != Type::Continuous || m_levels.size() < 2)
        throw std::logic_error("Continuous LOD requires a dynamic mesh level");

    m_continuousReductionPercent = std::clamp(reductionPercent, 0, 99);
    m_levels[1].mesh = m_progressiveMesh.meshAtReduction(
        static_cast<float>(m_continuousReductionPercent) / 100.0f);
    return m_levels[1].mesh;
}

LOD::Type LOD::type() const noexcept
{
    return m_type;
}

float LOD::continuousMinDistance() const noexcept
{
    return m_continuousMinDistance;
}

float LOD::continuousMaxDistance() const noexcept
{
    return m_continuousMaxDistance;
}

bool LOD::manualProgressEnabled() const noexcept
{
    return m_manualProgressEnabled;
}

float LOD::manualProgress() const noexcept
{
    return m_manualProgress;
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

    if (m_type == Type::Continuous && m_levels.size() > 1)
    {
        selection.levelIndex =
            continuousReductionPercent(cameraPosition, objectPosition) == 0 ? 0 : 1;
        selection.crossFadeLevelIndex = selection.levelIndex;
        return selection;
    }

    for (std::size_t i = 0; i < m_levels.size(); ++i)
    {
        if (distance >= m_levels[i].minDistance)
            selection.levelIndex = i;
        else
            break;
    }

    selection.crossFadeLevelIndex = selection.levelIndex;

    if ((m_type == Type::AlphaCrossFade || m_type == Type::DitheredCrossFade) && selection.levelIndex + 1 < m_levels.size())
    {
        const float boundary = m_levels[selection.levelIndex + 1].minDistance;
        const float lower = std::max(0.0f, boundary - m_crossFadeRange);
        selection.crossFadeLevelIndex = selection.levelIndex + 1;

        const float transitionLength = std::max(boundary - lower, 0.0001f);
        selection.crossFadeFactor = std::clamp((distance - lower) / transitionLength, 0.0f, 1.0f);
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