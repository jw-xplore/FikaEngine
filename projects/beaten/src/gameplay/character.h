#pragma once
#include <fika_engine.h>
#include "../components/health_component.h"
#include "../components/melee_component.h"

using namespace FikaEngine;

class Character
{
private:
	Body* body = nullptr;
	RigidBodyComponent* rbCmp = nullptr;
	float speed = 10.0f;
	glm::vec3 lastDirection = glm::vec3(-1, 0, 0);
	glm::vec3 cameraOffset = glm::vec3(0, 2, 10);

	// Components
	MeshComponent* meshCmp = nullptr;
	MeleeComponent* meleeCmp = nullptr;
	SpritesheetComponent* spritesheetCmp = nullptr;
	HealthComponent* healthCmp = nullptr;

	void onDeath(Entity& entity);

public:
	Character() {}
	~Character() {}

	void init(Entity& owner);
	void move(glm::vec3 velocity);
	void attack();
	void applyDamage(int damage);
};