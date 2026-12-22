#include "scene.h"
#include <utility>

Scene::Scene() :
    m_camera(),
    m_meshes(),
    m_objectInstances()
{
    m_camera.resize (1600, 900);
}

Scene::MeshID Scene::addMesh(const Mesh &mesh)
{
    m_meshes.push_back(mesh);
    return static_cast<MeshID>(m_meshes.size() - 1);
}

Scene::ObjectInstanceID Scene::uploadObjectInstance(
    const ObjectInstance &objectInstance)
{
    // Register the object instance
    m_objectInstances.push_back(objectInstance);

    const ObjectInstanceID objectID =
        static_cast<ObjectInstanceID>(
            m_objectInstances.size() - 1
        );

    // Assign a default name if necessary
    if (m_objectInstances.back().name().empty())
    {
        m_objectInstances.back().setName(
            "Object_" + std::to_string(objectID)
        );
    }

    return objectID;
}

bool Scene::removeObjectInstance(ObjectInstanceID objectInstanceID)
{
    // Check object validity
    if (objectInstanceID >= m_objectInstances.size())
    {
        return false;
    }

    // Remove the object instance
    m_objectInstances.erase(
        m_objectInstances.begin() + objectInstanceID
    );

    return true;
}

void Scene::clear()
{
    // Remove all object instances
    m_objectInstances.clear();

    // Remove all meshes
    m_meshes.clear();
}

void Scene::replaceContent(Scene &source)
{
    // Prevent self-replacement
    if (this == &source)
    {
        return;
    }

    // Remove existing scene content
    clear();

    // Transfer meshes and object instances
    m_meshes = std::move(source.m_meshes);

    m_objectInstances =
        std::move(source.m_objectInstances);
}
