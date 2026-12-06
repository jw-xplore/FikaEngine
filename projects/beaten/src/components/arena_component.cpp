#include "arena_component.h"
#include "core/fika_servers.h"
#include "core/ecs/ecs_manager.h"
#include "core/ecs/entity.h"

const unsigned int ArenaComponent::componentId;

//-------------------------------------------------------
// Component
//-------------------------------------------------------

void ArenaComponent::start()
{

}

void ArenaComponent::update(float dt)
{

}

void ArenaComponent::onRemove()
{

}

nlohmann::json ArenaComponent::serialize()
{
	nlohmann::json js = nlohmann::json::object();
	js["id"] = componentId;

	return js;
}

void ArenaComponent::deserialize(nlohmann::json js)
{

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
