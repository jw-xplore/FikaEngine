#include "arena_component.h"
#include "core/fika_servers.h"
#include "core/ecs/ecs_manager.h"
#include "core/ecs/entity.h"
#include "../gameplay/gamemode_story.h"
#include "../content_manager.h"
#include "health_component.h"

const unsigned int ArenaComponent::componentId;

//-------------------------------------------------------
// Component
//-------------------------------------------------------

void ArenaComponent::start()
{
	isActive = false;
	currentWave = 0;
	waveTimer = 0;

	gameMode = static_cast<GameModeStory*>(FikaServers::getLevelManager().getCurrentLevel()->gameMode);
	rbCmp = static_cast<RigidBodyComponent*>(FikaServers::getECSManager().findComponent(*owner, RigidBodyComponent::componentId));

	// Setup scale
	glm::vec3 rbScale = rbCmp->getTransform()->getLocalScale();
	glm::vec2 scale = glm::vec2(rbScale.x, rbScale.z);
	this->size = size;
	Box* boxCollider = static_cast<Box*>(rbCmp->getBody()->shape);

	if (boxCollider)
	{
		boxCollider->volume = rbScale;
		FikaServers::getPhysicsSolver().getCollisionSolver().getDebugMeshes()[boxCollider]->setCustomScale(rbScale);
		rbCmp->getTransform()->setLocalScale(glm::vec3(1.0f));
	}

	rbCmp->getBody()->onEnterEvent.addListener(
		[this](Body& body)
		{
			onBodyEnter(body);
		}
	);

	// Test setup
	addWave(1, 1);
}

void ArenaComponent::update(float dt)
{
	if (!isActive)
	{
		return;
	}

	// Stop if all wave has been processed 
	if (currentWave >= waves.size())
	{
		gameMode->setCurrentArena(nullptr);
		isActive = false;

		for (Entity* wall : walls)
		{
			FikaServers::getECSManager().removeEntity(*wall);
		}

		FikaServers::getECSManager().removeEntity(*owner);

		return;
	}

	// Progress wave spawning
	ArenaWave& wave = waves[currentWave];

	if (!wave.wasSpawned)
	{
		if (waveTimer < wave.spawnDelay)
		{
			waveTimer += dt;
		}
		else
		{
			spawnCurrentWave();
			wave.wasSpawned = true;
		}
	}

	// Progress to next wave
	if (wave.wasSpawned)
	{
		if (wave.aliveEnemies <= 0)
		{
			currentWave++;
			waveTimer = 0;
		}
	}
}

void ArenaComponent::onRemove()
{

}

nlohmann::json ArenaComponent::serialize()
{
	nlohmann::json js = nlohmann::json::object();
	js["id"] = componentId;

	size_t size = waves.size();

	nlohmann::json jsonWaves = nlohmann::json::array();

	for (ArenaWave& wave : waves)
	{
		nlohmann::json jsonWave = nlohmann::json();
		jsonWave["spawnCount"] = wave.spawnCount;
		jsonWave["spawnDelay"] = wave.spawnDelay;
		jsonWaves.push_back(jsonWave);
	}

	js["waves"] = jsonWaves;

	return js;
}

void ArenaComponent::deserialize(nlohmann::json js)
{
	nlohmann::json jsonWaves = js["waves"];

	for (auto& jsonWave : jsonWaves.items())
	{
		nlohmann::json value = jsonWave.value();

		int spawnCount = value["spawnCount"];
		float spawnDelay = value["spawnCount"];

		addWave(spawnCount, spawnDelay);
	}

}

void ArenaComponent::addWave(int spawnCount, float spawnDelay)
{
	ArenaWave wave;
	wave.spawnCount = spawnCount;
	wave.aliveEnemies = spawnCount;
	wave.spawnDelay = spawnDelay;

	waves.push_back(wave);
}

void ArenaComponent::onBodyEnter(Body& body)
{
	if (isActive)
	{
		return;
	}

	Entity* entity = FikaServers::getPhysicsSolver().getBodyEntity(body);

	if (!entity || entity->getName() != "player")
	{
		return;
	}

	// Add walls
	glm::vec3 position = rbCmp->getTransform()->getLocalPosition();

	// Left
	walls.push_back(addWall(glm::vec3(position.x - size.x * 0.5f - 2, 0, position.z), glm::vec3(2, 2, size.y + 4)));
	// Right
	walls.push_back(addWall(glm::vec3(position.x + size.x * 0.5f + 2, 0, position.z), glm::vec3(2, 2, size.y + 4)));
	// Back
	walls.push_back(addWall(glm::vec3(position.x, 0, position.z - size.y * 0.5f - 2), glm::vec3(size.x + 4, 2, 2)));
	// Front
	walls.push_back(addWall(glm::vec3(position.x, 0, position.z + size.y * 0.5f + 2), glm::vec3(size.x + 4, 2, 2)));

	// Activate
	gameMode->setCurrentArena(this);
	isActive = true;
}

Entity* ArenaComponent::addWall(glm::vec3 position, glm::vec3 size)
{
	Entity* wall = FikaServers::getECSManager().addEntity("ArenaWall");

	RigidBodyComponent* rb = static_cast<RigidBodyComponent*>(wall->addComponent(RigidBodyComponent::componentId));
	rb->setType(EBodyType::Static);
	rb->setBoxCollider(size);
	rb->getTransform()->setPosition(position);

	rb->addLayer("ArenaWalls");
	rb->addAllInteractiveLayers();
	rb->removeInteractiveLayer("Enemy");

	return wall;
}

void ArenaComponent::spawnCurrentWave()
{
	ArenaWave& wave = waves[currentWave];

	for (size_t i = 0; i < wave.spawnCount; i++)
	{
		const int max = size.y * 0.5f;
		const int min = -size.y * 0.5f;

		srand(static_cast<unsigned int>(std::time(0)) + i);
		int y = rand() % (max - min + 1) + min;

		int side = rand() % (1 - 0 + 1) + 0;
		if (side == 0)
		{
			side = -1;
		}

		const float offset = 10;
		glm::vec3 pos = rbCmp->getTransform()->getLocalPosition() + glm::vec3(side * size.x * 0.5f + side * offset, 0, y);
		Entity& enemy = ContentManager::createEnemy(pos);
		
		// Setup dying callback
		HealthComponent* healthCmp = dynamic_cast<HealthComponent*>(FikaServers::getECSManager().findComponent(enemy, HealthComponent::componentId));

		healthCmp->onDeath.addListener(
			[this](Entity& entity)
			{
				waves[currentWave].aliveEnemies--;
			}
		);
	}
}

//-------------------------------------------------------
// System
//-------------------------------------------------------

ArenaComponentUpdater::ArenaComponentUpdater()
{
}

void ArenaComponentUpdater::init(size_t poolSize)
{
	ArenaComponentUpdater* updater = new ArenaComponentUpdater();
	updater->components.init("Arena Components", poolSize);
	updater->targetComponentId = ArenaComponent::componentId;

	FikaServers::getECSManager().registerUpdaters(updater);
}

void ArenaComponentUpdater::update(float dt)
{
	int size = components.getUsedAmount();

	for (size_t i = 0; i < size; i++)
	{
		components[i].update(dt);
	}
}

ECSComponent* ArenaComponentUpdater::addComponent()
{
	return components.allocate();
}

void ArenaComponentUpdater::removeComponent(ECSComponent& component)
{
	ArenaComponent* casted = static_cast<ArenaComponent*>(&component);
	assert(casted != nullptr);
	components.remove(casted);
}

void ArenaComponentUpdater::clear()
{
	entityOwnedComponents.clear();
	components.deallocate();
}

ECSComponent* ArenaComponentUpdater::getComponentById(int id)
{
	return &components[id];
}