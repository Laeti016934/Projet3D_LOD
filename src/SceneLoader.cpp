#include "SceneLoader.h"

#include "mesh.h"
#include "triangle.h"

#include <iostream>
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <vector>
#include <glm/gtx/matrix_decompose.hpp>
#include <glm/gtx/euler_angles.hpp>
#include <glm/gtc/quaternion.hpp>

static std::string extractObjectName(const std::string &filename)
{
    // Remove the directory path
    size_t slashPosition = filename.find_last_of("/\\");

    std::string name = filename.substr(
        slashPosition == std::string::npos
            ? 0
            : slashPosition + 1
    );

    // Remove the file extension
    size_t dotPosition = name.find_last_of('.');

    if (dotPosition != std::string::npos)
    {
        name = name.substr(0, dotPosition);
    }

    return name;
}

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

    object.setName(extractObjectName(filename));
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

static Mesh convertMesh(const aiMesh *mesh)
{
    std::vector<glm::vec3> positions;
    std::vector<glm::vec3> normals;
    std::vector<Triangle> triangles;

    positions.reserve(mesh->mNumVertices);
    normals.reserve(mesh->mNumVertices);
    triangles.reserve(mesh->mNumFaces);

    // Convert vertices and normals
    for (unsigned int i = 0; i < mesh->mNumVertices; ++i)
    {
        const aiVector3D &position = mesh->mVertices[i];

        positions.emplace_back(
            position.x,
            position.y,
            position.z
        );

        if (mesh->HasNormals())
        {
            const aiVector3D &normal = mesh->mNormals[i];

            normals.emplace_back(
                normal.x,
                normal.y,
                normal.z
            );
        }
        else
        {
            normals.emplace_back(0.0f, 1.0f, 0.0f);
        }
    }

    // Convert faces into triangles
    for (unsigned int i = 0; i < mesh->mNumFaces; ++i)
    {
        const aiFace &face = mesh->mFaces[i];

        if (face.mNumIndices != 3)
        {
            continue;
        }

        triangles.emplace_back(
            face.mIndices[0],
            face.mIndices[1],
            face.mIndices[2]
        );
    }

    return Mesh(positions, normals, triangles);
}

static glm::mat4 convertMatrix(const aiMatrix4x4 &matrix)
{
    return glm::mat4(
        matrix.a1, matrix.b1, matrix.c1, matrix.d1,
        matrix.a2, matrix.b2, matrix.c2, matrix.d2,
        matrix.a3, matrix.b3, matrix.c3, matrix.d3,
        matrix.a4, matrix.b4, matrix.c4, matrix.d4
    );
}

static bool decomposeTransform(
    const glm::mat4 &transform,
    glm::vec3 &translation,
    glm::vec3 &rotation,
    glm::vec3 &scale)
{
    glm::quat orientation;
    glm::vec3 skew;
    glm::vec4 perspective;

    if (!glm::decompose(
            transform,
            scale,
            orientation,
            translation,
            skew,
            perspective))
    {
        return false;
    }

    // Convert quaternion to rotation matrix
    glm::mat4 rotationMatrix = glm::mat4_cast(orientation);

    // Extract Euler angles using the engine's XYZ order
    glm::extractEulerAngleXYZ(
        rotationMatrix,
        rotation.x,
        rotation.y,
        rotation.z
    );

    return true;
}

static bool processNode(
    const aiNode *node,
    const glm::mat4 &parentTransform,
    const std::vector<Scene::MeshID> &meshIDs,
    Scene &scene)
{
    // Convert the node's local transformation
    glm::mat4 localTransform =
        convertMatrix(node->mTransformation);

    // Compute the global transformation
    glm::mat4 globalTransform =
        parentTransform * localTransform;

    // Create an instance for each referenced mesh
    for (unsigned int i = 0; i < node->mNumMeshes; ++i)
    {
        unsigned int meshIndex = node->mMeshes[i];

        if (meshIndex >= meshIDs.size())
        {
            std::cerr << "[SceneLoader] Invalid mesh index: "
                    << meshIndex << std::endl;

            return false;
        }

        glm::vec3 translation(0.0f);
        glm::vec3 rotation(0.0f);
        glm::vec3 scale(1.0f);

        if (!decomposeTransform(
                globalTransform,
                translation,
                rotation,
                scale))
        {
            std::cerr << "[SceneLoader] Invalid transform: "
                    << node->mName.C_Str()
                    << std::endl;

            return false;
        }

        // Create the object instance
        ObjectInstance object;

        // Retrieve the original node name
        std::string objectName = node->mName.C_Str();

        // Distinguish instances when a node contains multiple meshes
        if (node->mNumMeshes > 1)
        {
            objectName += "_" + std::to_string(i + 1);
        }

        object.setName(objectName);

        object.setActiveMeshID(meshIDs[meshIndex]);
        object.setTranslation(translation);
        object.setRotation(rotation);
        object.setScaling(scale);

        // Register the instance in the scene
        Scene::ObjectInstanceID objectID =
            scene.uploadObjectInstance(object);

        // Display debug information
        std::cout << "\n[SceneLoader] Object created: "
                  << scene.objectInstance(objectID).name()
                  << std::endl;

        std::cout << "  Object ID: "
                  << objectID << std::endl;

        std::cout << "  Mesh ID: "
                  << meshIDs[meshIndex] << std::endl;

        std::cout << "  Translation: "
                  << translation.x << ", "
                  << translation.y << ", "
                  << translation.z << std::endl;

        glm::vec3 rotationDegrees = glm::degrees(rotation);

        std::cout << "  Rotation: "
                  << rotationDegrees.x << ", "
                  << rotationDegrees.y << ", "
                  << rotationDegrees.z << std::endl;

        std::cout << "  Scale: "
                  << scale.x << ", "
                  << scale.y << ", "
                  << scale.z << std::endl;
    }

    // Recursively process child nodes
    for (unsigned int i = 0; i < node->mNumChildren; ++i)
    {
        if (!processNode(
                node->mChildren[i],
                globalTransform,
                meshIDs,
                scene))
        {
            return false;
        }
    }

    return true;
}

bool SceneLoader::loadScene(
    const std::string &filename,
    Scene &scene)
{
    Assimp::Importer importer;

    // Import the scene
    const aiScene *importedScene = importer.ReadFile(
        filename,
        aiProcess_Triangulate |
        aiProcess_GenSmoothNormals |
        aiProcess_JoinIdenticalVertices
    );

    // Check import validity
    if (!importedScene ||
        (importedScene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) ||
        !importedScene->mRootNode ||
        !importedScene->HasMeshes())
    {
        std::cerr << "[Assimp] Import failed: "
                  << importer.GetErrorString()
                  << std::endl;

        return false;
    }

    // Save the initial scene state
    const std::size_t initialMeshCount =
        scene.meshes().size();

    const std::size_t initialObjectCount =
        scene.objectInstances().size();

    // Restore the initial state if the import fails
    const auto rollbackImport = [&]()
    {
        auto &objects = scene.objectInstances();
        auto &meshes = scene.meshes();

        objects.erase(
            objects.begin() + initialObjectCount,
            objects.end()
        );

        meshes.erase(
            meshes.begin() + initialMeshCount,
            meshes.end()
        );
    };

    // Display scene information
    std::cout << "\n========== Assimp Import ==========\n";

    std::cout << "File: " << filename << std::endl;
    std::cout << "Meshes: "
              << importedScene->mNumMeshes << std::endl;
    std::cout << "Materials: "
              << importedScene->mNumMaterials << std::endl;

    // Display mesh information
    for (unsigned int i = 0;
         i < importedScene->mNumMeshes;
         ++i)
    {
        const aiMesh *mesh = importedScene->mMeshes[i];

        std::cout << "\n--- Mesh " << i << " ---\n";

        std::cout << "Name: "
                  << mesh->mName.C_Str() << std::endl;

        std::cout << "Vertices: "
                  << mesh->mNumVertices << std::endl;

        std::cout << "Faces: "
                  << mesh->mNumFaces << std::endl;

        std::cout << "Has normals: "
                  << (mesh->HasNormals() ? "Yes" : "No")
                  << std::endl;
    }

    std::cout << "\n===================================\n";

    // Store the correspondence between Assimp meshes
    // and engine mesh IDs
    std::vector<Scene::MeshID> meshIDs;

    meshIDs.reserve(importedScene->mNumMeshes);

    std::cout << "\n--- Mesh Conversion ---\n";

    for (unsigned int i = 0; i < importedScene->mNumMeshes; ++i)
    {
        const aiMesh *assimpMesh = importedScene->mMeshes[i];

        // Convert the Assimp mesh
        Mesh mesh = convertMesh(assimpMesh);

        // Check mesh validity
        if (mesh.positions().empty() ||
            mesh.triangles().empty())
        {
            std::cerr << "[SceneLoader] Invalid or empty mesh: "
                    << assimpMesh->mName.C_Str()
                    << std::endl;

            rollbackImport();

            return false;
        }

        // Register the mesh in our scene
        Scene::MeshID meshID = scene.addMesh(mesh);

        // Store its engine ID
        meshIDs.push_back(meshID);

        std::cout << "[SceneLoader] Mesh converted: "
                << assimpMesh->mName.C_Str()
                << " | Engine Mesh ID: " << meshID
                << " | Vertices: " << mesh.positions().size()
                << " | Triangles: " << mesh.triangles().size()
                << std::endl;
    }

    std::cout << "\n--- Object Instance Creation ---\n";

    // Create object instances
    if (!processNode(
            importedScene->mRootNode,
            glm::mat4(1.0f),
            meshIDs,
            scene))
    {
        std::cerr << "[SceneLoader] Object creation failed."
                << std::endl;

        rollbackImport();

        return false;
    }

    // Ensure that at least one object has been created
    if (scene.objectInstances().size() == initialObjectCount)
    {
        std::cerr << "[SceneLoader] No object created."
                << std::endl;

        rollbackImport();

        return false;
    }

    std::cout << "\n========== Import Complete ==========\n";

    return true;
}
