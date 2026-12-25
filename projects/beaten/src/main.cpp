#include <iostream>
#include <fika_engine.h>

#include "content_manager.h"
#include "components/player_component.h"
#include "components/health_component.h"
#include "components/melee_component.h"
#include "components/enemy_component.h"
#include "components/arena_component.h"
#include "gameplay/gamemode_story.h"
#include <ctime>

using namespace FikaEngine;

ContentManager contentManager;

void stressTest(int crates)
{
    const int max = 10;
    const int min = 0;

    for (size_t i = 0; i < crates; i++)
    {
        srand(static_cast<unsigned int>(std::time(nullptr)) + i);

        int x = rand() % (max - min + 1) + min;
        int z = rand() % (max - min + 1) + min;

        Entity& crate = contentManager.createWall(glm::vec3(x, 0, z), false);
    }
}

void componentsInit()
{
    TransformComponentUpdater::init(POOL_DEFAULT_SIZE);
    RigidBodyComponentUpdater::init(POOL_DEFAULT_SIZE);
    MeshComponentUpdater::init(POOL_DEFAULT_SIZE);
    SpritesheetComponentUpdater::init(POOL_DEFAULT_SIZE);

    // Project components
    MeleeComponentUpdater::init(POOL_DEFAULT_SIZE);
    HealthComponentUpdater::init(POOL_DEFAULT_SIZE);
    PlayerComponentUpdater::init(1);
    EnemyComponentUpdater::init(POOL_DEFAULT_SIZE);
    ArenaComponentUpdater::init(16);
}

void start()
{
    componentsInit();
    contentManager.init();
   
    //FikaServers::getLevelManager().addLevel("test", "assets/levels/oneCreateLevel.json", new GameModeStory());
    FikaServers::getLevelManager().addLevel("test", "assets/levels/testLevel.json", new GameModeStory());
    FikaServers::getLevelManager().useLevel("test");

    bool makePrefabs = false;

    if (makePrefabs)
    {
        contentManager.makePrefabs({
            &contentManager.createPlayer(glm::vec3(0)),
            &contentManager.createWall(glm::vec3(0)),
            &contentManager.createGround(glm::vec3(0), glm::vec2(0)),
            &contentManager.createArena(glm::vec2(0), glm::vec2(0)),
            &contentManager.createHouse(glm::vec3(0))
            });
    }


    bool load = false;

    if (!load)
    {
        Entity& player = contentManager.createPlayer(glm::vec3(0, 0, 0));
        Entity& crate = contentManager.createWall(glm::vec3(0, 0, -2));
        contentManager.createHouse(glm::vec3(0, 0, -8));
        contentManager.createGround(glm::vec3(0, -1, 0), glm::vec2(100, 20));
        contentManager.createArena(glm::vec2(10, 0), glm::vec2(15, 8));
        contentManager.createArena(glm::vec2(36, 0), glm::vec2(15, 8));

        //FikaServers::getECSManager().saveEntities("assets/levels/oneCreateLevel.json");
    }
    else
    {
        FikaServers::getLevelManager().loadLevel("test");
    }

    /*
    Entity& enemy = contentManager.createEnemy(glm::vec3(4, 0, 0));
    Entity& enemy1 = contentManager.createEnemy(glm::vec3(-4, 0, 0));
    contentManager.createEnemy(glm::vec3(-6, 0, 0));
    //contentManager.createEnemy(glm::vec3(5, 0, 0));
    */

    // Stress test
    stressTest(0);
}

void update(float dt)
{
    // Test reload
    InputManager input = FikaServers::getInputManager();
    if (input.isKeyPressed(Key::R) || input.isGamepadButtonPressed(Gamepad::DPAD_Left))
    {
        FikaServers::getMainRenderer().clear();
        FikaServers::getDebugRenderer().clear();
        FikaServers::getECSManager().clearEntities();
        FikaServers::getPhysicsSolver().clear();
        FikaServers::getLevelManager().loadLevel("test");
    }
}

int main()
{
    FikaEngine::Game game;
    game.setup(start, update);
    game.run();
}