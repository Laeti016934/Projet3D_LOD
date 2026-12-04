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
#include "application.h"
#include "objectinstance.h"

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

    auto sphereLOD = std::make_shared<LOD>(sphereMesh, sphereID, LOD::Type::Discrete);
    sphereLOD->addLevel(10.0f, airplaneMesh, airplaneID);
    sphereLOD->addLevel(20.0f, elephantMesh, elephantID);

    ObjectInstance lodInstance(sphereLOD);
    lodInstance.setScaling(glm::vec3(5.0f));
    lodInstance.setTranslation(glm::vec3(0.0f));

    auto squareLOD = std::make_shared<LOD>(squareMesh, squareID);
    ObjectInstance squareInstance(squareLOD, ObjectInstance::Square);
    squareInstance.setScaling(glm::vec3(30.0f));
    squareInstance.setTranslation(glm::vec3(0.0f, -5.0f, 0.0f));
    squareInstance.setRotation(glm::vec3(-M_PI / 2.0f, 0.0f, 0.0f));

    g_mainScene.uploadObjectInstance(lodInstance);

    auto ditherLOD = std::make_shared<LOD>(
        sphereMesh,
        sphereID,
        LOD::Type::DitheredCrossFade,
        8.0f);
    ditherLOD->addLevel(10.0f, airplaneMesh, airplaneID);
    ditherLOD->addLevel(20.0f, elephantMesh, elephantID);

    ObjectInstance ditherInstance(ditherLOD);
    ditherInstance.setScaling(glm::vec3(5.0f));
    ditherInstance.setTranslation(glm::vec3(12.0f, 0.0f, 0.0f));

    g_mainScene.uploadObjectInstance(ditherInstance);
    g_mainScene.uploadObjectInstance(squareInstance);

    Application app(argc, argv);
    app.setScene(&g_mainScene);

    glutMainLoop ();

    return EXIT_SUCCESS;
}

