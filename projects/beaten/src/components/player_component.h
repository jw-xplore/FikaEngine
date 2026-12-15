#pragma once
#include "core/ecs/component.h"
#include "core/ecs/component_updater.h"
#include "core/pool_allocator.h"
#include "fika_engine.h"
#include "../gameplay/character.h"
#include "../gameplay/player_hud.h"
#include "../gameplay/gamemode_story.h"

#include "melee_component.h"

using namespace FikaEngine;

//-------------------------------------------------------
// Component
//-------------------------------------------------------

/**
 * @brief 
 */
class PlayerComponent : public ECSComponent
{
private:
	Character character;
	PlayerHUD hud;

	Body* body;
	RigidBodyComponent* rbCmp;

	GameModeStory* gameMode = nullptr;

	float speed = 10;
	glm::vec3 lastDirection = glm::vec3(-1, 0, 0);
	glm::vec3 cameraOffset = glm::vec3(0, 1, 6);

	// Components
	MeshComponent* meshCmp = nullptr;
	MeleeComponent* meleeCmp = nullptr;
	SpritesheetComponent* spritesheetCmp = nullptr;
	HealthComponent* healthCmp = nullptr;

public:
	PlayerComponent() {}
	static const unsigned int componentId = 11740; // Do not change id
	unsigned int getComponentId() const override { return componentId; }
	void start() override;
	void update(float dt) override;
	void onRemove() override;
	nlohmann::json serialize() override;
	void deserialize(nlohmann::json js) override;

	void movement(float dt);
	void updateCamera(float dt);
	void attack(float dt);
	void animationHandling(float dt);
	void hudUpdate(float dt);

	Character& getCharacter() { return character; }
};

//-------------------------------------------------------
// System
//-------------------------------------------------------

/**
 * @brief Holds pool of PlayerComponent and run updates on them through ECS manager
 */
class PlayerComponentUpdater : public ComponentUpdater
{
private:
	PoolAllocator<PlayerComponent> components = PoolAllocator<PlayerComponent>("Player Components");

public:
	PlayerComponentUpdater();

	/**
	 * @brief Call once at start to enable PlayerComponent pool update.
	 * Order of init call reflects in which order will updaters be processed.
	 */
	static void init(size_t poolSize);
	void update(float dt) override;
	ECSComponent* addComponent() override;
	void removeComponent(ECSComponent& component) override;
	void clear() override;
};
