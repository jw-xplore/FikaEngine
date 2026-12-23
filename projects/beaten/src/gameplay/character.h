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
	float speed = 6.0f;
	float acceleration = 60.0f;
	float decceleration = 80.0f;
	glm::vec3 lastDirection = glm::vec3(-1, 0, 0);
	glm::vec3 cameraOffset = glm::vec3(0, 2, 10);
	
	float dashSpeed = 14.0f;
	float maxDashTime = 0.2f;
	glm::vec3 dashDirection = glm::vec3(0.0f);
	float dashTimer = 0.0f;

	float stunTimer = 0.0f;

	// Components
	MeshComponent* meshCmp = nullptr;
	MeleeComponent* meleeCmp = nullptr;
	SpritesheetComponent* spritesheetCmp = nullptr;
	HealthComponent* healthCmp = nullptr;

	void onDeath(Entity& entity);

public:
	Character() {}
	~Character() {}

	Body& getBody() { return *body; }

	void init(Entity& owner);
	void move(float dt, glm::vec3 direction);
	void attack(bool heavy = false);
	void applyDamage(int damage);
	void dash(glm::vec3 direction);
	void tossAway(glm::vec3 force, float stunTime = 0.0f);
	void slowdown(float dt);

	bool isStunned() { return stunTimer > 0.0f; }
	bool isDashing() { return dashTimer > 0.0f; }
	bool canDash();

	void setSpeed(float speed) { this->speed = speed; }
};