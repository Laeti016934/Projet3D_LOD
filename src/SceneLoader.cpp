#include "SceneLoader.h"

#include <iostream>

bool SceneLoader::loadObject(
    const std::string &filename,
    Scene &scene,
    const glm::vec3 &position,
    const glm::vec3 &scale,
    const glm::vec3 &rotation)
{
    // Load the mesh
    Mesh mesh;

    if (!mesh.load(filename))
    {
        std::cerr << "[SceneLoader] Failed to load: "
                  << filename << std::endl;

        return false;
    }

    // Check mesh validity
    if (mesh.positions().empty() || mesh.triangles().empty())
    {
        std::cerr << "[SceneLoader] Empty mesh: "
                  << filename << std::endl;

        return false;
    }

    // Register the mesh in the scene
    Scene::MeshID meshID = scene.addMesh(mesh);

    // Create an object instance without LOD
    ObjectInstance object;
    object.setActiveMeshID(meshID);

    // Apply transformations
    object.setTranslation(position);
    object.setScaling(scale);
    object.setRotation(rotation);

    // Register the object instance in the scene
    scene.uploadObjectInstance(object);

    std::cout << "[SceneLoader] Object loaded: "
              << filename << std::endl;

    return true;
}