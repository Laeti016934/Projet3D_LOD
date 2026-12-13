#pragma once

#include "MeshSimplification.h"

#include <cstddef>
#include <limits>
#include <utility>
#include <vector>

#include <glm/glm.hpp>


//* STEP 0: LOD Simple, chargement de maillage direct. Prendre plusieurs niveaux de détails pour un mesh, puis les charger en fonction de la distance
//* STEP 1: LOD Crossfade, chargement et transition
//* STEP 2: LOD Continu par Progressive Mesh (simplification progressive)
//! Step 3: Frustum culling, Occlusion Culling, Imposteur etc... Tester le lag avec ces LOD
//! STEP 4: Création terrain, on utilise le compute shader pour dupliquer les meshs (pour de l'herbe). Tester le lag avec ces LOD.
//! STEP 5 (OPTIONEL): LOD Nainite

class LOD
{
public:
    enum class Type
    {
        Discrete,
        AlphaCrossFade,
        DitheredCrossFade,
        Continuous
    };

    using MeshID = uint32_t;

    struct Level
    {
        float minDistance;
        Mesh mesh;
        MeshID meshID;
    };

    struct Selection
    {
        std::size_t levelIndex;
        std::size_t crossFadeLevelIndex;
        float crossFadeFactor;
    };

    explicit LOD(Mesh baseMesh,
                 MeshID baseMeshID,
                 Type type = Type::Discrete,
                 float crossFadeRange = 20.0f);
    ~LOD();

    LOD(const LOD &) = default;
    LOD &operator=(const LOD &) = default;
    LOD(LOD &&) noexcept = default;
    LOD &operator=(LOD &&) noexcept = default;

    void addLevel(float minDistance, Mesh mesh, MeshID meshID);
    void reserveLevels(std::size_t count);
    void clearLevels();

    void setType(Type type);
    void setCrossFadeRange(float range);
    void setContinuousRange(float minDistance, float maxDistance);
    void setManualProgress(bool enabled, float progress);
    int continuousReductionPercent(const glm::vec3 &cameraPosition,
                                   const glm::vec3 &objectPosition = glm::vec3(0.0f)) const;
    bool continuousMeshNeedsUpdate(int reductionPercent) const noexcept;
    void setProgressiveMesh(ProgressiveMeshData progressiveMesh);
    const Mesh &updateContinuousMesh(int reductionPercent);

    Type type() const noexcept;
    float continuousMinDistance() const noexcept;
    float continuousMaxDistance() const noexcept;
    bool manualProgressEnabled() const noexcept;
    float manualProgress() const noexcept;
    std::size_t levelCount() const noexcept;
    const Level &level(std::size_t index) const;

    Selection select(const glm::vec3 &cameraPosition,
                     const glm::vec3 &objectPosition = glm::vec3(0.0f)) const;
    const Mesh &meshAt(const glm::vec3 &cameraPosition,
                       const glm::vec3 &objectPosition = glm::vec3(0.0f)) const;

private:
    Type m_type;
    float m_crossFadeRange;
    float m_continuousMinDistance;
    float m_continuousMaxDistance;
    bool m_manualProgressEnabled;
    float m_manualProgress;
    int m_continuousReductionPercent;
    ProgressiveMeshData m_progressiveMesh;
    std::vector<Level> m_levels;
};
