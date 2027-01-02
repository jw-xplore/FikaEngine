#pragma once
#include "core/ecs/component.h"
#include "core/ecs/component_updater.h"
#include "core/pool_allocator.h"

using namespace FikaEngine;

//-------------------------------------------------------
// Component
//-------------------------------------------------------

/**
 * @brief
 */
class WaveComponent : public ECSComponent
{
private:

public:
	int arenaId = 0;
	int order = 0;
	int spawnCount = 1;
	int aliveEnemies = 0;
	float spawnDelay = 0;
	bool wasSpawned = false;
	bool registered = false;

	WaveComponent() {}
	static const unsigned int componentId = 23436; // Do not change id
	unsigned int getComponentId() const override { return componentId; }
	void start() override;
	void update(float dt) override;
	void onRemove() override;
	nlohmann::json serialize() override;
	void deserialize(nlohmann::json js) override;
};

//-------------------------------------------------------
// System
//-------------------------------------------------------

/**
 * @brief Holds pool of WaveComponent and run updates on them through ECS manager
 */
class WaveComponentUpdater : public ComponentUpdater
{
private:
	PoolAllocator<WaveComponent> components;

public:
	WaveComponentUpdater();

	/**
	 * @brief Call once at start to enable WaveComponent pool update.
	 * Order of init call reflects in which order will updaters be processed.
	 */
	static void init(size_t poolSize);
	void update(float dt) override;
	ECSComponent* addComponent() override;
	void removeComponent(ECSComponent& component) override;
	void clear() override;
	ECSComponent* getComponentById(int id) override;
};
