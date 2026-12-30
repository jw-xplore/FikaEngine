#pragma once
#include "core/ecs/component.h"
#include "core/ecs/component_updater.h"
#include "core/pool_allocator.h"
#include <fika_engine.h>
#include "../gameplay/character.h"
#include "../components/player_component.h"

#include "melee_component.h"
#include "health_component.h"

using namespace FikaEngine;

//-------------------------------------------------------
// Component
//-------------------------------------------------------

/**
 * @brief
 */
class EnemyComponent : public ECSComponent
{
private:
	Character character;
	float speed = 2;

	// Components
	SpritesheetComponent* spritesheetCmp = nullptr;
	RigidBodyComponent* rigidbodyCmp = nullptr;
	MeleeComponent* meleeCmp = nullptr;
	HealthComponent* healthCmp = nullptr;

	Transform* transform = nullptr;
	PlayerComponent* player = nullptr;
	Transform* playerTransform = nullptr;

	float dyingTimer = 0.0f;

public:
	EnemyComponent() {}
	static const unsigned int componentId = 23227; // Do not change id
	unsigned int getComponentId() const override { return componentId; }
	void start() override;
	void update(float dt) override;
	void onRemove() override;
	nlohmann::json serialize() override;
	void deserialize(nlohmann::json js) override;

	void movement(float dt);
	void attack(float dt);
	void animationHandling(float dt);

	Character& getCharacter() { return character; }
};

//-------------------------------------------------------
// System
//-------------------------------------------------------

/**
 * @brief Holds pool of EnemyComponent and run updates on them through ECS manager
 */
class EnemyComponentUpdater : public ComponentUpdater
{
private:
	PoolAllocator<EnemyComponent> components;

public:
	EnemyComponentUpdater();

	/**
	 * @brief Call once at start to enable EnemyComponent pool update.
	 * Order of init call reflects in which order will updaters be processed.
	 */
	static void init(size_t poolSize);
	void update(float dt) override;
	ECSComponent* addComponent() override;
	void removeComponent(ECSComponent& component) override;
	void clear() override;
	ECSComponent* getComponentById(int id) override;
};
