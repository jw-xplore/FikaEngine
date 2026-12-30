#include "melee_component.h"
#include "core/fika_servers.h"
#include "core/ecs/ecs_manager.h"
#include "core/ecs/entity.h"

#include "health_component.h"
#include "player_component.h"
#include "enemy_component.h"

const unsigned int MeleeComponent::componentId;

//-------------------------------------------------------
// Component
//-------------------------------------------------------

void MeleeComponent::start()
{
	transform = FikaServers::getECSManager().findEntityTransform(*owner);
}

void MeleeComponent::update(float dt)
{
	executeActiveAttack(dt);
}

void MeleeComponent::onRemove()
{

}

nlohmann::json MeleeComponent::serialize()
{
	nlohmann::json js = nlohmann::json::object();
	js["id"] = componentId;
	js["attackCollisionLayers"] = attackCollisionLayers;

	return js;
}

void MeleeComponent::deserialize(nlohmann::json js)
{
	attackCollisionLayers = js["attackCollisionLayers"];
}

void MeleeComponent::executeActiveAttack(float dt)
{
	if (currentAttack < 0)
	{
		return;
	}

	attackTimer += dt;

	// Select used attack
	MeleeAttack* activeAttack = &attacks[currentAttack];
	if (usingHeavyAttack)
	{
		activeAttack = &heavyAttack;
	}

	float collisionCheckTime = activeAttack->attackDelay + activeAttack->attackCheckTime;
	float hangTime = collisionCheckTime + activeAttack->postAttackDelay;

	attackState = EMeleeAttackState::Attacking;


	if (attackTimer > activeAttack->attackDelay && attackTimer < collisionCheckTime)
	{
		if (hitCheckDone)
		{
			return;
		}

		attackState = EMeleeAttackState::Hitting;

		// Check collision
		glm::vec3 start = transform->getLocalPosition();
		float distance = activeAttack->distance;
		
		std::vector<Contact> hits;
		bool hitFound = FikaServers::getPhysicsSolver().getCollisionSolver().raycastMultiple(hits, start, attackDirection, distance, attackCollisionLayers);
		FikaServers::getMainRenderer().addLine(Line(start, start + attackDirection * distance, glm::vec3(0.9, 0.8, 0.4)));

		if (hitFound)
		{
			for (Contact& hit : hits)
			{
				// Deal damage
				Entity* hitEntity = FikaServers::getPhysicsSolver().getBodyEntity(*hit.body);
				if (!hitEntity)
				{
					hitCheckDone = true;
					return;
				}

				// Damage
				HealthComponent* healthCmp = static_cast<HealthComponent*>(FikaServers::getECSManager().findComponent(*hitEntity, HealthComponent::componentId));

				if (healthCmp)
				{
					healthCmp->dealDamage(activeAttack->damage);
				}

				// Knockback
				glm::vec3 dir = glm::normalize(attackDirection);

				PlayerComponent* playerCmp = static_cast<PlayerComponent*>(FikaServers::getECSManager().findComponent(*hitEntity, PlayerComponent::componentId));
				if (playerCmp)
				{
					playerCmp->getCharacter().tossAway(dir * activeAttack->knockback, activeAttack->stunTime);
				}

				EnemyComponent* enemyCmp = static_cast<EnemyComponent*>(FikaServers::getECSManager().findComponent(*hitEntity, EnemyComponent::componentId));
				if (enemyCmp)
				{
					enemyCmp->getCharacter().tossAway(dir * activeAttack->knockback, activeAttack->stunTime);
				}
			}
		}

		hitCheckDone = true;
	}
	else if (attackTimer > collisionCheckTime && attackTimer < hangTime)
	{
		// Wait for next attack
		attackState = EMeleeAttackState::Hanging;
	}
	else if (attackTimer > hangTime)
	{
		// Done
		currentAttack = -1;
		hitCheckDone = false;
		usingHeavyAttack = false;
		attackTimer = 0.0f;
		attackState = EMeleeAttackState::None;
	}
}

bool MeleeComponent::canHit()
{
	const float distanceShorting = 0.5f;

	glm::vec3 start = transform->getLocalPosition();
	float distance = attacks[getNextAttack()].distance * distanceShorting;

	Contact hit;
	bool hitFound = FikaServers::getPhysicsSolver().getCollisionSolver().raycast(hit, start, attackDirection, distance, attackCollisionLayers);

	return hitFound;
}

void MeleeComponent::startAttack(int attackId)
{
	if (attackId < 0 || attackId >= attacks.size())
	{
		std::cout << "Attack overflow: " << attackId << "\n";
		return;
	}

	currentAttack = attackId;
	hitCheckDone = false;
	attackTimer = 0.0f;
	usingHeavyAttack = false;
}

void MeleeComponent::startHeavyAttack()
{
	startAttack(0);
	usingHeavyAttack = true;
}

void MeleeComponent::cancelCurrentAttack()
{
	currentAttack = -1;
	hitCheckDone = false;
	attackTimer = 0.0f;
	attackState = EMeleeAttackState::None;
}

int MeleeComponent::getNextAttack()
{
	int id = currentAttack + 1;
	if (id >= attacks.size())
	{
		id = 0;
	}

	return id;
}

void MeleeComponent::setHeavyAttack(const MeleeAttack& attack)
{
	heavyAttack = MeleeAttack(
		attack.damage,
		attack.distance,
		attack.attackDelay,
		attack.knockback,
		attack.stunTime
		);
}

void MeleeComponent::setAttackCollisionLayer(std::string name)
{
	unsigned int id = FikaServers::getPhysicsSolver().getLayerNameBit(name);
	attackCollisionLayers = id;
}

//-------------------------------------------------------
// System
//-------------------------------------------------------

MeleeComponentUpdater::MeleeComponentUpdater()
{
}

void MeleeComponentUpdater::init(size_t poolSize)
{
	MeleeComponentUpdater* updater = new MeleeComponentUpdater();
	updater->components.init("Melee Components", poolSize);
	updater->targetComponentId = MeleeComponent::componentId;

	FikaServers::getECSManager().registerUpdaters(updater);
}

void MeleeComponentUpdater::update(float dt)
{
	int size = components.getUsedAmount();

	for (size_t i = 0; i < size; i++)
	{
		components[i].update(dt);
	}
}

ECSComponent* MeleeComponentUpdater::addComponent()
{
	return components.allocate();
}

void MeleeComponentUpdater::removeComponent(ECSComponent& component)
{
	MeleeComponent* casted = static_cast<MeleeComponent*>(&component);
	assert(casted != nullptr);
	components.remove(casted);
}

void MeleeComponentUpdater::clear()
{
	entityOwnedComponents.clear();
	components.deallocate();
}

ECSComponent* MeleeComponentUpdater::getComponentById(int id)
{
	return &components[id];
}