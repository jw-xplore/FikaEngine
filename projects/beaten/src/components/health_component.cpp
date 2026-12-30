#include "health_component.h"
#include "core/fika_servers.h"
#include "core/ecs/ecs_manager.h"
#include "core/ecs/entity.h"

const unsigned int HealthComponent::componentId;

//-------------------------------------------------------
// Component
//-------------------------------------------------------

void HealthComponent::start()
{
	hp = maxHp;
	isDying = false;
}

void HealthComponent::update(float dt)
{

}

void HealthComponent::onRemove()
{
	onDamage.clearListeners();
	onDeath.clearListeners();
}

nlohmann::json HealthComponent::serialize()
{
	nlohmann::json js = nlohmann::json::object();
	js["id"] = componentId;
	js["hp"] = hp;
	js["maxHp"] = maxHp;

	return js;
}

void HealthComponent::deserialize(nlohmann::json js)
{
	hp = js["hp"];
	maxHp = js["maxHp"];
}

void HealthComponent::dealDamage(int dmg)
{
	if (ignoreDamage)
	{
		return;
	}

	hp -= dmg;
	onDamage.broadcast(*owner, hp, dmg);

	if (hp <= 0 && !isDying)
	{
 		onDeath.broadcast(*owner);
		isDying = true;
	}
}

void HealthComponent::heal(int amount)
{
	hp += amount;
	if (hp > maxHp)
	{
		hp = maxHp;
	}
}

//-------------------------------------------------------
// System
//-------------------------------------------------------

HealthComponentUpdater::HealthComponentUpdater()
{
}

void HealthComponentUpdater::init(size_t poolSize)
{
	HealthComponentUpdater* updater = new HealthComponentUpdater();
	updater->components.init("Health Components", poolSize);
	updater->targetComponentId = HealthComponent::componentId;

	FikaServers::getECSManager().registerUpdaters(updater);
}

void HealthComponentUpdater::update(float dt)
{
	int size = components.getUsedAmount();

	for (size_t i = 0; i < size; i++)
	{
		components[i].update(dt);
	}
}

ECSComponent* HealthComponentUpdater::addComponent()
{
	return components.allocate();
}

void HealthComponentUpdater::removeComponent(ECSComponent& component)
{
	HealthComponent* casted = static_cast<HealthComponent*>(&component);
	assert(casted != nullptr);
	components.remove(casted);
}

void HealthComponentUpdater::clear()
{
	entityOwnedComponents.clear();
	components.deallocate();
}

ECSComponent* HealthComponentUpdater::getComponentById(int id)
{
	return &components[id];
}