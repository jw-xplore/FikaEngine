#include "arena_component.h"
#include "core/fika_servers.h"
#include "core/ecs/ecs_manager.h"
#include "core/ecs/entity.h"
#include "../gameplay/gamemode_story.h"

const unsigned int ArenaComponent::componentId;

//-------------------------------------------------------
// Component
//-------------------------------------------------------

void ArenaComponent::start()
{
	gameMode = static_cast<GameModeStory*>(FikaServers::getLevelManager().getCurrentLevel()->gameMode);
	rbCmp = static_cast<RigidBodyComponent*>(FikaServers::getECSManager().findComponent(*owner, RigidBodyComponent::componentId));

	// Test
	gameMode->setCurrentArena(this);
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

void ArenaComponent::setup(glm::vec2 position, glm::vec2 size)
{
	this->size = size;

	rbCmp->getTransform()->setLocalPosition(glm::vec3(position.x, 0, position.y));
	rbCmp->setBoxCollider(glm::vec3(size.x, 2, size.y));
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
