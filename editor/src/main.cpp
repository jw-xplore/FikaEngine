#include "fika_engine.h"
#include <fstream>
#include <string>
#include <iostream>

#include "editor.h"

/**
 * @brief Fika Editor main
 */

using namespace FikaEngine;

FikaEditor::Editor editor;

void start()
{
    CameraManager& cameraManager = FikaServers::getCameraManager();
    //cameraManager->useFreeCamera(true);
    cameraManager.getMainCamera()->move(glm::vec3(0, 2, 6), glm::vec3(0,0,-1));

    //cameraManager->getFreeCamera()->lookAt(glm::vec3(0, 0, 1));
    //editor.loadProject();
	//editor.runGame();

    //editor.placeObject(glm::vec3(0, 0, 0));

    // TODO: Have engine components initilized at engine
    TransformComponentUpdater::init(POOL_DEFAULT_SIZE);
    RigidBodyComponentUpdater::init(POOL_DEFAULT_SIZE);
    MeshComponentUpdater::init(POOL_DEFAULT_SIZE);

    editor.init();
    //editor.loadProject();
}

void update(float dt)
{
    Renderer& debugRender = FikaServers::getDebugRenderer();
    glm::vec3 start = glm::vec3(0);

    debugRender.addLine(Line(start, start + glm::vec3(1, 0, 0), glm::vec3(1, 0, 0)));
    debugRender.addLine(Line(start, start + glm::vec3(0, 1, 0), glm::vec3(0, 1, 0)));
    debugRender.addLine(Line(start, start + glm::vec3(0, 0, 1), glm::vec3(0, 0, 1)));

    editor.update(dt);
}

void postUpdate(float dt)
{
    editor.debugUI(glfwGetCurrentContext());
    FikaServers::getDebugRenderer().setEnableRendering(true);
}

int main()
{
    FikaEngine::Game game;
    game.setup(start, update, postUpdate);
    game.run();
}