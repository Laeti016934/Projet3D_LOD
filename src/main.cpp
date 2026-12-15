// -------------------------------------------
// based on gMini : a minimal OpenGL/GLUT
// application for 3D graphics.
// Copyright (C) 2006-2026 Tamy Boubekeur,
// Noura Faraj, Nicolas Lutz
// All rights reserved.
// -------------------------------------------

// -------------------------------------------
// This code is not entirely clean
// (too many global variables for instance,
// structures in main.cpp), it is
// for learning purposes only.
// -------------------------------------------

#include <iostream>
#include <vector>
#include <string>
#include <cstdio>
#include <cstdlib>
#include <memory>

#include <float.h>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "LOD.h"
#include "MeshSimplification.h"
#include "application.h"
#include "objectinstance.h"
#include "SceneLoader.h"

// ------------------------------------
// GLUT function implementations
// GLUT is an OpenGL helper which allows to create window systems for OpenGL applications,
// implementing both display and input management.
// GLUT requires several functions to be given as function pointers to determine its behaviour,
// such as how to draw, what to do when nothing happens, how to handle keys or mouse movement.
// ------------------------------------

Scene g_mainScene;

// ------------------------------------

int main(int argc, char ** argv)
{
    if (argc > 2) {
        exit (EXIT_FAILURE);
    }

    g_mainScene.camera().zoom(0.5f);

    Mesh sphereMesh;
    sphereMesh.load("data/unit_sphere_n.off");
    Scene::MeshID sphereID = g_mainScene.addMesh(sphereMesh);

    Mesh airplaneMesh;
    airplaneMesh.load("data/avion_n.off");
    Scene::MeshID airplaneID = g_mainScene.addMesh(airplaneMesh);

    Mesh squareMesh;
    squareMesh.load("data/unit_square_n.off");
    Scene::MeshID squareID = g_mainScene.addMesh(squareMesh);

    Mesh elephantMesh;
    elephantMesh.load("data/elephant_n.off");
    Scene::MeshID elephantID = g_mainScene.addMesh(elephantMesh);

    Mesh sphereLODMedium = MeshSimplification::simplify(sphereMesh, 0.50f);
    Scene::MeshID sphereLODMediumID = g_mainScene.addMesh(sphereLODMedium);

    Mesh sphereLODLow = MeshSimplification::simplify(sphereMesh, 0.20f);
    Scene::MeshID sphereLODLowID = g_mainScene.addMesh(sphereLODLow);

    auto discretLOD = std::make_shared<LOD>(sphereMesh, sphereID, LOD::Type::Discrete);
    discretLOD->addLevel(10.0f, airplaneMesh, airplaneID);
    discretLOD->addLevel(20.0f, elephantMesh, elephantID);

    auto sphereLOD = std::make_shared<LOD>(sphereMesh, sphereID, LOD::Type::DitheredCrossFade, 8.0f);
    sphereLOD->addLevel(20.0f, sphereLODMedium, sphereLODMediumID);
    sphereLOD->addLevel(40.0f, sphereLODLow, sphereLODLowID);

    auto squareLOD = std::make_shared<LOD>(squareMesh, squareID);

    auto ditherLOD = std::make_shared<LOD>(sphereMesh, sphereID, LOD::Type::DitheredCrossFade, 8.0f);
    ditherLOD->addLevel(20.0f, airplaneMesh, airplaneID);
    ditherLOD->addLevel(40.0f, elephantMesh, elephantID);

    auto alphaLOD = std::make_shared<LOD>(sphereMesh, sphereID, LOD::Type::AlphaCrossFade, 8.0f);
    alphaLOD->addLevel(20.0f, airplaneMesh, airplaneID);
    alphaLOD->addLevel(40.0f, elephantMesh, elephantID);

    ObjectInstance squareInstance(squareLOD, ObjectInstance::Square);
    squareInstance.setScaling(glm::vec3(30.0f));
    squareInstance.setTranslation(glm::vec3(0.0f, -5.0f, 0.0f));
    squareInstance.setRotation(glm::vec3(-M_PI / 2.0f, 0.0f, 0.0f));

    ObjectInstance discretInstance(discretLOD);
    discretInstance.setScaling(glm::vec3(5.0f));
    discretInstance.setTranslation(glm::vec3(0.0f));

    ObjectInstance ditherInstance(ditherLOD);
    ditherInstance.setScaling(glm::vec3(3.0f));
    ditherInstance.setTranslation(glm::vec3(12.0f, 0.0f, 0.0f));

    ObjectInstance alphaInstance(alphaLOD);
    alphaInstance.setScaling(glm::vec3(3.0f));
    alphaInstance.setTranslation(glm::vec3(-12.0f, 0.0f, 0.0f));

    ObjectInstance sphereLODInstance(sphereLOD);
    sphereLODInstance.setScaling(glm::vec3(4.0f));
    sphereLODInstance.setTranslation(glm::vec3(24.0f, 0.0f, 0.0f));

    g_mainScene.uploadObjectInstance(ditherInstance);
    g_mainScene.uploadObjectInstance(alphaInstance);
    g_mainScene.uploadObjectInstance(squareInstance);
    g_mainScene.uploadObjectInstance(discretInstance);
    g_mainScene.uploadObjectInstance(sphereLODInstance);

    // Test object loading
    // SceneLoader::loadObject(
    //     "data/camel_n.off",
    //     g_mainScene,
    //     glm::vec3(0.0f, 0.0f, 10.0f),
    //     glm::vec3(3.0f)
    // );

    // Test Assimp scene import
    SceneLoader::loadScene(
        "data/test_scene.glb",
        g_mainScene
    );

    Application app(argc, argv);
    app.setScene(&g_mainScene);

    glutMainLoop ();

    return EXIT_SUCCESS;
}

