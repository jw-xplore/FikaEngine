#include "content_manager.h"
//#include "playerComponent.h"
#include <fstream>
#include <iostream>
#include "components/player_component.h"
#include "components/enemy_component.h"
#include "components/health_component.h"
#include "components/arena_component.h"
#include "components/wave_component.h"
#include "core/prefab_builder.h"

static std::string LAYER_ENVIRONMENT = "Environment";
static std::string LAYER_PLAYER = "Player";
static std::string LAYER_ENEMY = "Enemy";
static std::string LAYER_ARENA_WALLS = "ArenaWalls";

ContentManager::ContentManager()
{
    
}

ContentManager::~ContentManager()
{

}

void ContentManager::init()
{
    // Collision layers
    PhysicsSolver& physics = FikaServers::getPhysicsSolver();
    physics.setLayerNameById(LAYER_ENVIRONMENT, 0);
    physics.setLayerNameById(LAYER_PLAYER, 1);
    physics.setLayerNameById(LAYER_ENEMY, 2);
    physics.setLayerNameById(LAYER_ARENA_WALLS, 3);

    GPUResourceManager& gResourceManager = FikaServers::getGPUResourceManager();
    ECSManager& ecsManager = FikaServers::getECSManager();

    // Crate
    gResourceManager.loadMesh("assets/models/crate.obj", "crate");
    gResourceManager.loadTexture("assets/textures/crate.jpg", "crate");

    gResourceManager.debugPrint();
}

void ContentManager::makePrefabs(std::initializer_list<Entity*> entities)
{
    ECSManager& ecsManager = FikaServers::getECSManager();
    const char* folder = "assets/prefabs/";

    // Make player
    for (auto entity : entities)
    {
        std::string path = folder + entity->getName() + ".json";
        ecsManager.saveEntity(*entity, path.c_str());
        ecsManager.removeEntity(*entity);
    }

    /*
    // Make player
    Entity& player = createPlayer(glm::vec3(0));
    ecsManager.saveEntity(player, "assets/prefabs/player.json");
    ecsManager.removeEntity(player);
    */
}

Entity& ContentManager::createGround(glm::vec3 position, glm::vec2 scale)
{
    GPUResourceManager& gResourceManager = FikaServers::getGPUResourceManager();
    MeshResource* customMesh = gResourceManager.getMesh(GPUResourceManager::MESH_QUAD);
    TextureResource* customTexture = gResourceManager.loadTexture("assets/textures/ground.png", "ground");
    ShaderResource* basicShader = gResourceManager.getShader(GPUResourceManager::SHADER_BASIC);

    ECSManager& ecsManager = FikaServers::getECSManager();

    Entity* entity = FikaServers::getECSManager().addEntity("ground");

    // Transform
    TransformComponent* transformCmp = dynamic_cast<TransformComponent*>(ecsManager.addComponent(entity, TransformComponent::componentId));
    transformCmp->getTransform()->setPosition(position);
    transformCmp->getTransform()->setRotation(glm::vec3(90, 0, 0));

    // Mesh
    MeshComponent* meshCmp = dynamic_cast<MeshComponent*>(ecsManager.addComponent(entity, MeshComponent::componentId));
    meshCmp->setup(*customMesh, *basicShader, customTexture);
    meshCmp->getMeshInstance()->setCustomScale(glm::vec3(scale.x, scale.y, 1));

    return *entity;
}

Entity& ContentManager::createPlayer(glm::vec3 position)
{
    GPUResourceManager& gResourceManager = FikaServers::getGPUResourceManager();
    MeshResource* customMesh = gResourceManager.getMesh(GPUResourceManager::MESH_QUAD);
    TextureResource* customTexture = gResourceManager.loadTexture("assets/textures/player0.png", "char");
    ShaderResource* basicShader = gResourceManager.getShader(GPUResourceManager::SHADER_BASIC);

    ECSManager& ecsManager = FikaServers::getECSManager();

    Entity* entity = FikaServers::getECSManager().addEntity("player");

    // RB
    RigidBodyComponent* rb = dynamic_cast<RigidBodyComponent*>(ecsManager.addComponent(entity, RigidBodyComponent::componentId));
    //rb->setSphereCollider(1);
    rb->setCapsuleCollider(0.5, 2);
    rb->getTransform()->setPosition(position);

    rb->setLayer(LAYER_PLAYER);
    rb->addInteractiveLayer(LAYER_ENVIRONMENT);
    rb->addInteractiveLayer(LAYER_PLAYER);
    //rb->addInteractiveLayer(LAYER_ENEMY);
    rb->addInteractiveLayer(LAYER_ARENA_WALLS);

    // Mesh
    MeshComponent* meshCmp = dynamic_cast<MeshComponent*>(ecsManager.addComponent(entity, MeshComponent::componentId));
    meshCmp->setup(*customMesh, *basicShader, customTexture);

    // Melee
    MeleeComponent* meleeCmp = dynamic_cast<MeleeComponent*>(ecsManager.addComponent(entity, MeleeComponent::componentId));
    meleeCmp->setAttackCollisionLayer(LAYER_ENEMY);

    // Sprite sheet
    SpritesheetComponent* spriteSheetCmp = dynamic_cast<SpritesheetComponent*>(ecsManager.addComponent(entity, SpritesheetComponent::componentId));
    spriteSheetCmp->setupSheet(3, 6);

    // Health
    HealthComponent* healthCmp = dynamic_cast<HealthComponent*>(ecsManager.addComponent(entity, HealthComponent::componentId));

    // Player
    ecsManager.addComponent(entity, PlayerComponent::componentId);
    
    return *entity;
}

Entity& ContentManager::createWall(glm::vec3 position, bool solid)
{
    GPUResourceManager& gResourceManager = FikaServers::getGPUResourceManager();
    MeshResource* customMesh = gResourceManager.getMesh("crate");
    TextureResource* customTexture = gResourceManager.getTexture("crate");
    ShaderResource* basicShader = gResourceManager.getShader("basic");

    ECSManager& ecsManager = FikaServers::getECSManager();

    Entity* entity = FikaServers::getECSManager().addEntity("wall");

    // RB
    RigidBodyComponent* rb = dynamic_cast<RigidBodyComponent*>(ecsManager.addComponent(entity, RigidBodyComponent::componentId));
    rb->setBoxCollider(glm::vec3(2));
    rb->setType(EBodyType::Static);

    if (!solid)
    {
        rb->setType(EBodyType::Kinematic);
    }

    rb->getTransform()->setPosition(position);
    
    rb->setLayer(LAYER_ENVIRONMENT);
    rb->addInteractiveLayer(LAYER_ENVIRONMENT);
    rb->addInteractiveLayer(LAYER_PLAYER);
    rb->addInteractiveLayer(LAYER_ENEMY);

    // Mesh
    MeshComponent* meshCmp = dynamic_cast<MeshComponent*>(ecsManager.addComponent(entity, MeshComponent::componentId));
    meshCmp->setup(*customMesh, *basicShader, customTexture);

    return *entity;
}

Entity& ContentManager::createHouse(glm::vec3 position)
{
    GPUResourceManager& gResourceManager = FikaServers::getGPUResourceManager();
    MeshResource* customMesh = gResourceManager.loadMesh("assets/models/ph_house0.obj", "house0");
    TextureResource* customTexture = gResourceManager.loadTexture("assets/textures/ph_house0.png", "house0");
    ShaderResource* basicShader = gResourceManager.getShader("basic");

    ECSManager& ecsManager = FikaServers::getECSManager();

    Entity* entity = FikaServers::getECSManager().addEntity("house0");

    // RB
    RigidBodyComponent* rb = dynamic_cast<RigidBodyComponent*>(ecsManager.addComponent(entity, RigidBodyComponent::componentId));
    rb->setBoxCollider(glm::vec3(8, 2, 4));
    rb->setType(EBodyType::Static);

    position += glm::vec3(0, -1, 0);
    rb->getTransform()->setPosition(position);

    rb->setLayer(LAYER_ENVIRONMENT);
    rb->addInteractiveLayer(LAYER_ENVIRONMENT);
    rb->addInteractiveLayer(LAYER_PLAYER);
    rb->addInteractiveLayer(LAYER_ENEMY);

    // Mesh
    MeshComponent* meshCmp = dynamic_cast<MeshComponent*>(ecsManager.addComponent(entity, MeshComponent::componentId));
    meshCmp->setup(*customMesh, *basicShader, customTexture);

    return *entity;
}

Entity& ContentManager::createEnemy(glm::vec3 position)
{
    GPUResourceManager& gResourceManager = FikaServers::getGPUResourceManager();
    MeshResource* customMesh = gResourceManager.getMesh(GPUResourceManager::MESH_QUAD);
    TextureResource* customTexture = gResourceManager.loadTexture("assets/textures/enemysheet0.png", "enemy");
    ShaderResource* basicShader = gResourceManager.getShader(GPUResourceManager::SHADER_BASIC);

    ECSManager& ecsManager = FikaServers::getECSManager();

    Entity* entity = FikaServers::getECSManager().addEntity("enemy");

    // RB
    RigidBodyComponent* rb = dynamic_cast<RigidBodyComponent*>(ecsManager.addComponent(entity, RigidBodyComponent::componentId));
    //rb->setSphereCollider(1);
    rb->setCapsuleCollider(0.5, 2);
    rb->getTransform()->setPosition(position);

    rb->setLayer(LAYER_ENEMY);
    rb->addInteractiveLayer(LAYER_ENVIRONMENT);
    //rb->addInteractiveLayer(LAYER_PLAYER);
    rb->addInteractiveLayer(LAYER_ENEMY);
    PhysicsSolver::bodyFreezeMovement(*rb->getBody(), false, true, false);

    // Mesh
    MeshComponent* meshCmp = dynamic_cast<MeshComponent*>(ecsManager.addComponent(entity, MeshComponent::componentId));
    meshCmp->setup(*customMesh, *basicShader, customTexture);

    // Melee
    MeleeComponent* meleeCmp = dynamic_cast<MeleeComponent*>(ecsManager.addComponent(entity, MeleeComponent::componentId));
    meleeCmp->setAttackCollisionLayer(LAYER_PLAYER);

    meleeCmp->getAttacks().push_back(MeleeAttack(8, 2.0f, 1.0f, 20.0f, 1.0f));
    //meleeCmp->getAttacks().push_back(MeleeAttack(15, 2.0f, 0.75f, 5.0f, 0.25f));

    float attackTime0 = meleeCmp->getAttacks()[0].getAttackTime();
    //float attackTime1 = meleeCmp->getAttacks()[1].getAttackTime();

    // Sprite sheet
    SpritesheetComponent* spritesheetCmp = dynamic_cast<SpritesheetComponent*>(ecsManager.addComponent(entity, SpritesheetComponent::componentId));
    spritesheetCmp->setupSheet(5, 4);
    spritesheetCmp->addAnimation("die", 3, 0.8f);
    spritesheetCmp->addAnimation("damaged", 1, 1.0f);
    spritesheetCmp->addAnimation("attack", 3, attackTime0 * 0.9f);
    spritesheetCmp->addAnimation("run", 4, 0.75f);
    spritesheetCmp->addAnimation("idle", 2, 1.0f);

    spritesheetCmp->selectAnimation("idle");
    spritesheetCmp->setAnimationPlaying(true);

    // Health
    HealthComponent* healthCmp = dynamic_cast<HealthComponent*>(ecsManager.addComponent(entity, HealthComponent::componentId));

    // Enemy
    EnemyComponent* enemyCmp = dynamic_cast<EnemyComponent*>(ecsManager.addComponent(entity, EnemyComponent::componentId));
    enemyCmp->getCharacter().setSpeed(3);

    return *entity;
}

Entity& ContentManager::createArena(glm::vec2 position, glm::vec2 size)
{
    ECSManager& ecsManager = FikaServers::getECSManager();
    Entity* entity = ecsManager.addEntity("arena");

    // RB
    RigidBodyComponent* rb = dynamic_cast<RigidBodyComponent*>(ecsManager.addComponent(entity, RigidBodyComponent::componentId));
    rb->setType(EBodyType::Trigger);
    rb->setBoxCollider(glm::vec3(size.x, 4, size.y));
    rb->getTransform()->setLocalPosition(glm::vec3(position.x, 0, position.y));
    rb->getTransform()->setScale(glm::vec3(size.x, 4, size.y));

    // Arena
    ArenaComponent* arenaCmp = dynamic_cast<ArenaComponent*>(ecsManager.addComponent(entity, ArenaComponent::componentId));

    return *entity;
}

Entity& ContentManager::createWave(int arenaId, int order, int spawnCount)
{
    ECSManager& ecsManager = FikaServers::getECSManager();
    Entity* entity = ecsManager.addEntity("wave");

    WaveComponent* waveCmp = dynamic_cast<WaveComponent*>(ecsManager.addComponent(entity, WaveComponent::componentId));
    waveCmp->arenaId = arenaId;
    waveCmp->order = order;
    waveCmp->spawnCount = spawnCount;

    return *entity;
}