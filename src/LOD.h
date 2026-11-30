#pragma once

#include "objectinstance.h"
#include <cstddef>
#include <utility>
#include <vector>

#include <glm/glm.hpp>


// STEP 0: LOD Simple, chargement de maillage direct. Prendre plusieurs niveaux de détails pour un mesh, puis les charger en fonction de la distance
// STEP 1: LOD Crossfade, chargement et transition
// STEP 2: LOD Continu, à faire en utilisant le compute shader
// Step 3: Frustum culling, Occlusion Culling, Imposteur etc... Tester le lag avec ces LOD
// STEP 4: Création terrain, on utilise le compute shader pour dupliquer les meshs (pour de l'herbe). Tester le lag avec ces LOD.
// STEP 5 (OPTIONEL): LOD Nainite


class LOD
{
public:
    enum class Type
    {
        Discrete,
        CrossFade,
        Continuous
    };

    struct Level
    {
        float maxDistance;
        ObjectInstance object;
    };

    struct Selection
    {
        std::size_t levelIndex;
        std::size_t crossFadeLevelIndex;
        float crossFadeFactor;
    };

    explicit LOD(ObjectInstance baseObject, Type type = Type::Discrete, float crossFadeRange = 20.0f);
    ~LOD();

    LOD(const LOD &) = default;
    LOD &operator=(const LOD &) = default;
    LOD(LOD &&) noexcept = default;
    LOD &operator=(LOD &&) noexcept = default;

    void addLevel(float maxDistance, ObjectInstance object);
    void reserveLevels(std::size_t count);
    void clearLevels();

    void setType(Type type);
    void setCrossFadeRange(float range);

    Type type() const noexcept;
    std::size_t levelCount() const noexcept;
    const Level &level(std::size_t index) const;

    Selection select(const glm::vec3 &cameraPosition) const;
    const ObjectInstance &objectAt(const glm::vec3 &cameraPosition) const;

private:
    Level &mutableLevel(std::size_t index);

    Type m_type;
    float m_crossFadeRange;
    std::vector<Level> m_levels;
};
