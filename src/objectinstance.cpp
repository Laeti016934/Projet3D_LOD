#include "objectinstance.h"
#include "LOD.h"

#include <glm/gtc/matrix_transform.hpp>

ObjectInstance::ObjectInstance(std::shared_ptr<LOD> lod, PrimitiveInfo primitiveInfo)
    : m_name(""),
      m_lod(std::move(lod)),
      m_activeMeshID(0),
      m_crossFadeMeshID(0),
      m_crossFadeFactor(0.0f),
      m_primitiveInfo(primitiveInfo),
      m_modelMatrix(1.0f),
      m_scaling(1.0f),
      m_translation(0.0f),
      m_rotation(0.0f)
{}

ObjectInstance::~ObjectInstance() = default;

void ObjectInstance::setName(const std::string &name)
{
    m_name = name;
}

const std::string &ObjectInstance::name() const
{
    return m_name;
}

void ObjectInstance::rebaseTransform(glm::mat4 transform)
{
    updateTransform();
    m_modelMatrix = transform * m_modelMatrix;
}

void ObjectInstance::setScaling(const glm::vec3 &scaling)
{
    m_scaling = scaling;
    updateTransform();
}

void ObjectInstance::setTranslation(const glm::vec3 &translation)
{
    m_translation = translation;
    updateTransform();
}

void ObjectInstance::setRotation(const glm::vec3 &rotation)
{
    m_rotation = rotation;
    updateTransform();
}

void ObjectInstance::setLOD(std::shared_ptr<LOD> lod)
{
    if (lod)
    {
        m_lod = std::move(lod);
        if (m_lod->levelCount() > 0)
        {
            m_activeMeshID = m_lod->level(0).meshID;
            m_crossFadeMeshID = m_activeMeshID;
            m_crossFadeFactor = 0.0f;
        }
    }
    else
    {
        if (m_lod && m_lod->levelCount() > 0)
            m_activeMeshID = m_lod->level(0).meshID;
        m_lod.reset();
        m_crossFadeMeshID = m_activeMeshID;
        m_crossFadeFactor = 0.0f;
    }
}

void ObjectInstance::updateLOD(const glm::vec3 &cameraPosition)
{
    if (!m_lod || m_lod->levelCount() == 0)
        return;

    const LOD::Selection selection = m_lod->select(cameraPosition, m_translation);
    m_activeMeshID = m_lod->level(selection.levelIndex).meshID;
    m_crossFadeMeshID = m_lod->level(selection.crossFadeLevelIndex).meshID;
    m_crossFadeFactor = selection.crossFadeFactor;
}

const std::shared_ptr<LOD> &ObjectInstance::lod() const
{
    return m_lod;
}

ObjectInstance::MeshID ObjectInstance::meshID() const
{
    return m_activeMeshID;
}

ObjectInstance::MeshID ObjectInstance::crossFadeMeshID() const noexcept
{
    return m_crossFadeMeshID;
}

float ObjectInstance::crossFadeFactor() const noexcept
{
    return m_crossFadeFactor;
}

const glm::mat4 &ObjectInstance::modelMatrix() const
{
    return m_modelMatrix;
}

const glm::vec3 &ObjectInstance::scaling() const
{
    return m_scaling;
}

const glm::vec3 &ObjectInstance::translation() const
{
    return m_translation;
}

const glm::vec3 &ObjectInstance::rotation() const
{
    return m_rotation;
}

void ObjectInstance::updateTransform()
{
    const glm::mat4 id(1.0f);
    const glm::mat4 rotateX = glm::rotate(id, m_rotation.x, glm::vec3(1, 0, 0));
    const glm::mat4 rotateY = glm::rotate(id, m_rotation.y, glm::vec3(0, 1, 0));
    const glm::mat4 rotateZ = glm::rotate(id, m_rotation.z, glm::vec3(0, 0, 1));
    const glm::mat4 scale = glm::scale(id, m_scaling);
    const glm::mat4 translate = glm::translate(id, m_translation);

    m_modelMatrix = translate * rotateX * rotateY * rotateZ * scale;
}

void ObjectInstance::setActiveMeshID(MeshID meshID)
{
    m_activeMeshID = meshID;
    m_crossFadeMeshID = meshID;
    m_crossFadeFactor = 0.0f;
}