#pragma once

#include "openglmesh.h"
#include <memory>
#include <string>

class LOD;

class ObjectInstance
{
public:

    enum PrimitiveInfo
    {
        Mesh = 0,
        Sphere = 1,
        Square = 2
    };

    using MeshID = uint32_t;

    explicit ObjectInstance(std::shared_ptr<LOD> lod = nullptr,
                            PrimitiveInfo primitiveInfo = Mesh);
    ~ObjectInstance();

    void setName(const std::string &name);
    const std::string &name() const;

    void rebaseTransform(glm::mat4 transform = glm::mat4(1.0f));

    void setScaling(const glm::vec3 &scaling);
    void setTranslation(const glm::vec3 &translation);
    void setRotation(const glm::vec3 &rotation);
    void setLOD(std::shared_ptr<LOD> lod);
    void setActiveMeshID(MeshID meshID);
    void updateLOD(const glm::vec3 &cameraPosition);

    const std::shared_ptr<LOD> &lod() const;
    MeshID meshID() const;
    const glm::mat4 &modelMatrix() const;

    const glm::vec3 &scaling() const;
    const glm::vec3 &translation() const;
    const glm::vec3 &rotation() const;

    MeshID crossFadeMeshID() const noexcept;
    float crossFadeFactor() const noexcept;

private:

    void updateTransform();

    std::string m_name;
    std::shared_ptr<LOD> m_lod;
    MeshID m_activeMeshID;
    MeshID m_crossFadeMeshID;
    float m_crossFadeFactor;
    PrimitiveInfo m_primitiveInfo;
    glm::mat4 m_modelMatrix;
    glm::vec3 m_scaling;
    glm::vec3 m_translation;
    glm::vec3 m_rotation;
};
