#include "wave_component.h"
#include "core/fika_servers.h"
#include "core/ecs/ecs_manager.h"
#include "core/ecs/entity.h"

const unsigned int WaveComponent::componentId;

//-------------------------------------------------------
// Component
//-------------------------------------------------------

void WaveComponent::start()
{

}

void WaveComponent::update(float dt)
{

}

void WaveComponent::onRemove()
{

}

nlohmann::json WaveComponent::serialize()
{
	nlohmann::json js = nlohmann::json::object();
	js["id"] = componentId;

	js["arenaId"] = arenaId;
	js["order"] = order;
	js["spawnCount"] = spawnCount;
	js["spawnDelay"] = spawnDelay;

	return js;
}

void WaveComponent::deserialize(nlohmann::json js)
{
	arenaId = js["arenaId"];
	order = js["order"];
	spawnCount = js["spawnCount"];
	spawnDelay = js["spawnDelay"];
}

//-------------------------------------------------------
// System
//-------------------------------------------------------

WaveComponentUpdater::WaveComponentUpdater()
{
}

void WaveComponentUpdater::init(size_t poolSize)
{
	WaveComponentUpdater* updater = new WaveComponentUpdater();
	updater->components.init("Wave Components", poolSize);
	updater->targetComponentId = WaveComponent::componentId;

	FikaServers::getECSManager().registerUpdaters(updater);
}

void WaveComponentUpdater::update(float dt)
{
	int size = components.getUsedAmount();

	for (size_t i = 0; i < size; i++)
	{
		components[i].update(dt);
	}
}

ECSComponent* WaveComponentUpdater::addComponent()
{
	return components.allocate();
}

void WaveComponentUpdater::removeComponent(ECSComponent& component)
{
	WaveComponent* casted = static_cast<WaveComponent*>(&component);
	assert(casted != nullptr);
	components.remove(casted);
}

void WaveComponentUpdater::clear()
{
	entityOwnedComponents.clear();
	components.deallocate();
}

ECSComponent* WaveComponentUpdater::getComponentById(int id)
{
	return &components[id];
}
