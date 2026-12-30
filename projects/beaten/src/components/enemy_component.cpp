#include "enemy_component.h"
#include "core/fika_servers.h"
#include "core/ecs/ecs_manager.h"
#include "core/ecs/entity.h"

const unsigned int EnemyComponent::componentId;

//-------------------------------------------------------
// Component
//-------------------------------------------------------

void EnemyComponent::start()
{
	// Setup components
	spritesheetCmp = static_cast<SpritesheetComponent*>(FikaServers::getECSManager().findComponent(*owner, SpritesheetComponent::componentId));
	rigidbodyCmp = static_cast<RigidBodyComponent*>(FikaServers::getECSManager().findComponent(*owner, RigidBodyComponent::componentId));
	meleeCmp = static_cast<MeleeComponent*>(FikaServers::getECSManager().findComponent(*owner, MeleeComponent::componentId));
	healthCmp = static_cast<HealthComponent*>(FikaServers::getECSManager().findComponent(*owner, HealthComponent::componentId));

	character.init(*owner);

	transform = FikaServers::getECSManager().findEntityTransform(*owner);

	// Find player ref
	Entity& playerEntity = FikaServers::getGameManager().getPlayerEnity();
	player = static_cast<PlayerComponent*>(FikaServers::getECSManager().findComponent(playerEntity, PlayerComponent::componentId));
	playerTransform = FikaServers::getECSManager().findEntityTransform(playerEntity);

	dyingTimer = 3.0f;
}

void EnemyComponent::update(float dt)
{
	if (!healthCmp->isAlive())
	{
		spritesheetCmp->selectAnimation("die");
		spritesheetCmp->setAnimationLooping(false);
		character.slowdown(dt);
		meleeCmp->cancelCurrentAttack();

		dyingTimer -= dt;
		if (dyingTimer <= 0)
		{
			FikaServers::getECSManager().removeEntity(*owner);
		}

		return;
	}

	movement(dt);
	attack(dt);
	animationHandling(dt);
}

void EnemyComponent::onRemove()
{

}

nlohmann::json EnemyComponent::serialize()
{
	nlohmann::json js = nlohmann::json::object();
	js["id"] = componentId;

	return js;
}

void EnemyComponent::deserialize(nlohmann::json js)
{

}

void EnemyComponent::movement(float dt)
{
	if (meleeCmp->isAttacking())
	{
		character.move(dt, glm::vec3(0.0f));
		return;
	}

	// Follow player
	if (playerTransform)
	{
		glm::vec3 direction = playerTransform->getLocalPosition() - transform->getLocalPosition();
		direction = glm::normalize(direction);

		character.move(dt, direction * speed);
	}
}

void EnemyComponent::attack(float dt)
{
	EMeleeAttackState state = meleeCmp->getAttackState();

	if (player->getCharacter().isStunned())
	{
		return;
	}

	// Check is attacking
	if (state == EMeleeAttackState::Attacking || state == EMeleeAttackState::Hitting)
	{
		return;
	}

	// Check distance
	if (!meleeCmp->canHit())
	{
		return;
	}

	// Attack
	if (state == EMeleeAttackState::None || state == EMeleeAttackState::Hanging)
	{
		character.attack();
	}
}

void EnemyComponent::animationHandling(float dt)
{
	// Stunned
	if (character.isStunned())
	{
		spritesheetCmp->selectAnimation("damaged");
		spritesheetCmp->setAnimationLooping(false);
		return;
	}

	// Attack
	if (meleeCmp->getCurrentAttack() == 0)
	{
		spritesheetCmp->selectAnimation("attack");
		spritesheetCmp->setAnimationLooping(false);
		return;
	}

	// Movement
	if (character.getBody().velocity != glm::vec3(0.0f))
	{
		spritesheetCmp->selectAnimation("run");
		spritesheetCmp->setAnimationLooping(true);
	}
	else
	{
		spritesheetCmp->selectAnimation("idle");
		spritesheetCmp->setAnimationLooping(true);
	}
}

//-------------------------------------------------------
// System
//-------------------------------------------------------

EnemyComponentUpdater::EnemyComponentUpdater()
{
}

void EnemyComponentUpdater::init(size_t poolSize)
{
	EnemyComponentUpdater* updater = new EnemyComponentUpdater();
	updater->components.init("Enemy Components", poolSize);
	updater->targetComponentId = EnemyComponent::componentId;

	FikaServers::getECSManager().registerUpdaters(updater);
}

void EnemyComponentUpdater::update(float dt)
{
	int size = components.getUsedAmount();

	for (size_t i = 0; i < size; i++)
	{
		components[i].update(dt);
	}
}

ECSComponent* EnemyComponentUpdater::addComponent()
{
	return components.allocate();
}

void EnemyComponentUpdater::removeComponent(ECSComponent& component)
{
	EnemyComponent* casted = static_cast<EnemyComponent*>(&component);
	assert(casted != nullptr);
	components.remove(casted);
}

void EnemyComponentUpdater::clear()
{
	entityOwnedComponents.clear();
	components.deallocate();
}

ECSComponent* EnemyComponentUpdater::getComponentById(int id)
{
	return &components[id];
}