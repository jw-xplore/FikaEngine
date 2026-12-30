#pragma once
#include "core/ecs/component.h"
#include "core/ecs/component_updater.h"
#include "core/pool_allocator.h"
#include <fika_engine.h>

using namespace FikaEngine;

class GameModeStory;

//-------------------------------------------------------
// Component
//-------------------------------------------------------

struct ArenaWave
{
	int spawnCount = 1;
	int aliveEnemies = 0;
	float spawnDelay = 0;
	bool wasSpawned = false;
};

/**
 * @brief
 */
class ArenaComponent : public ECSComponent
{
private:
	bool isActive = false;
	int currentWave = 0;
	float waveTimer = 0;

	GameModeStory* gameMode = nullptr;

	std::vector<ArenaWave> waves;
	glm::vec2 size = glm::vec2(10, 4);

	RigidBodyComponent* rbCmp;
	std::vector<Entity*> walls;

	void onBodyEnter(Body& body);
	Entity* addWall(glm::vec3 position, glm::vec3 size);

public:
	ArenaComponent() {}

	static const unsigned int componentId = 31612; // Do not change id
	unsigned int getComponentId() const override { return componentId; }
	void start() override;
	void update(float dt) override;
	void onRemove() override;
	nlohmann::json serialize() override;
	void deserialize(nlohmann::json js) override;

	glm::vec2 getSize() { return size; }
	void addWave(int spawnCount, float spawnDelay);

	void spawnCurrentWave();

};

//-------------------------------------------------------
// System
//-------------------------------------------------------

/**
 * @brief Holds pool of ArenaComponent and run updates on them through ECS manager
 */
class ArenaComponentUpdater : public ComponentUpdater
{
private:
	PoolAllocator<ArenaComponent> components;

public:
	ArenaComponentUpdater();

	/**
	 * @brief Call once at start to enable ArenaComponent pool update.
	 * Order of init call reflects in which order will updaters be processed.
	 */
	static void init(size_t poolSize);
	void update(float dt) override;
	ECSComponent* addComponent() override;
	void removeComponent(ECSComponent& component) override;
	void clear() override;
	ECSComponent* getComponentById(int id) override;
};
