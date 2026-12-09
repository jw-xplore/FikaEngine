#include "ecs_manager.h"
#include "component.h"
#include "entity.h"
#include <cassert>
#include "component_updater.h"
#include "core/transform.h"
#include "components/transform_component.h"
#include "components/rigidbody_component.h"
#include <fstream>
#include "core/game_resource_manager.h"
#include "core/fika_servers.h"

namespace FikaEngine
{
	ECSManager::~ECSManager()
	{
		// TODO: Consider non-pointer updaters
		for (auto& updater : updaters)
		{
			delete updater;
		}

		updaters.clear();
	}

	void ECSManager::init()
	{
		updaters.reserve(64);
	}

	void ECSManager::update(float dt)
	{
		for (auto& updater : updaters)
		{
			updater->update(dt);
		}
	}

	int ECSManager::registerUpdaters(ComponentUpdater* system)
	{
		int pos = updaters.size();
		updaters.push_back(system);

		int id = system->getTargetComponentId();
		componentIdUpdaters[system->getTargetComponentId()] = system;
		//std::cout << "Register updater id: " << id << "\n";

		return pos;
	}

	Entity* ECSManager::addEntity(std::string name)
	{
		Entity* entity = entities.allocate();
		entity->setName(name);
		return entity;
	}

	void ECSManager::removeEntity(Entity& entity)
	{
		std::vector<ECSComponent*>& components = entityComponets[entity.getId()];

		for (ECSComponent*& comp : components)
		{
			comp->onRemove();
			unsigned int id = comp->getComponentId();
			componentIdUpdaters[id]->removeEntityLink(entity);
			componentIdUpdaters[id]->removeComponent(*comp);
		}

		entityComponets.erase(entity.getId());
		entities.remove(&entity);
  	}

	ECSComponent* ECSManager::addComponent(Entity* entity, unsigned int componentId)
	{
		bool systemExist = componentIdUpdaters.find(componentId) != componentIdUpdaters.end();
		if (!systemExist)
		{
			std::cout << "Fail to add component. System for id: " << componentId << " was never registered \n";
			std::cout << "Add system into ECSManager \n";
			assert(false);
		}

		// Add component to system
		ComponentUpdater* updater = componentIdUpdaters[componentId];
		ECSComponent* comp = updater->addComponent();
		updater->storeOwner(entity, comp);
			
		comp->setOwnerEntity(entity);
		comp->start();

		// Store relation
		entityComponets[entity->getId()].push_back(comp);

		return comp;
	}

	ECSComponent* ECSManager::findComponent(Entity& entity, unsigned int componentId)
	{
		return componentIdUpdaters[componentId]->getComponent(entity);
	}

	Transform* ECSManager::findEntityTransform(Entity& entity)
	{
		// Transform component
		ECSComponent* cmp = componentIdUpdaters[TransformComponent::componentId]->getComponent(entity);
		TransformComponent* transformCmp = static_cast<TransformComponent*>(cmp);
		if (transformCmp)
			return transformCmp->getTransform();

		// Rigidbody component
		cmp = componentIdUpdaters[RigidBodyComponent::componentId]->getComponent(entity);
		RigidBodyComponent* rbCmp = static_cast<RigidBodyComponent*>(cmp);
		if (rbCmp)
			return rbCmp->getTransform();
			
		return nullptr;
	}

	ComponentUpdater* ECSManager::getUpdater(unsigned int componentId)
	{
		return componentIdUpdaters[componentId];
	}

	nlohmann::json ECSManager::serializeEntity(Entity& entity)
	{
		nlohmann::json js = nlohmann::json::object();

		std::vector<ECSComponent*>& components = entityComponets[entity.getId()];

		nlohmann::json jsonEntity = nlohmann::json::object();
		nlohmann::json jsonComponents = nlohmann::json::array();

		for (ECSComponent*& comp : components)
		{
			nlohmann::json jsonCmp = comp->serialize();
			jsonComponents.push_back(jsonCmp);
		}

		jsonEntity["name"] = entity.getName();
		jsonEntity["components"] = jsonComponents;

		js["entity"] = jsonEntity;
		return js;
	}

	void ECSManager::addEntityFromJson(nlohmann::json js)
	{
		Entity* entity = addEntity();

		// Components
		nlohmann::json jsonEntity = js["entity"];
		nlohmann::json jsonComponents = jsonEntity["components"];

		for (auto& jsComp : jsonComponents.items())
		{
			unsigned int id = jsComp.value()["id"];
			ECSComponent* component = addComponent(entity, id);
			component->deserialize(jsComp.value());
		}
	}

	nlohmann::json ECSManager::serializeEntities()
	{
		size_t size = entities.getUsedAmount();
		nlohmann::json js = nlohmann::json::object();

		nlohmann::json jsonEntities = nlohmann::json::array();

		for (size_t i = 0; i < size; i++)
		{
			Entity& entity = entities[i];
			nlohmann::json jsonEntity = serializeEntity(entity);
			jsonEntities.push_back(jsonEntity);
		}

		js["entities"] = jsonEntities;

		return js;
	}

	nlohmann::json ECSManager::serializeEditorEntities()
	{
		size_t size = entities.getUsedAmount();
		nlohmann::json js = nlohmann::json::object();

		nlohmann::json jsonEntities = nlohmann::json::array();

		for (size_t i = 0; i < size; i++)
		{
			Entity& entity = entities[i];
			Transform* transform = findEntityTransform(entity);

			nlohmann::json jsonEntity = entity.getSourcePrefab()->data;
			overrideJsonEntityTransform(jsonEntity, transform->getGlobalTransform());
			jsonEntities.push_back(jsonEntity);
		}

		js["entities"] = jsonEntities;

		return js;
	}

	void ECSManager::overrideJsonEntityTransform(nlohmann::json& jsonEntity, glm::mat4& transform)
	{
		nlohmann::json& jsonComponent = jsonEntity["entity"]["components"];

		for (auto& jsComp : jsonComponent.items())
		{
			unsigned int id = jsComp.value()["id"];
			if (id == TransformComponent::componentId || id == RigidBodyComponent::componentId)
			{
				// Override
				jsComp.value()["transform"] = Transform::serializeMatrix(transform);
				return;
			}
		}
	}

	bool ECSManager::saveEntities(const char* filePath)
	{
		nlohmann::json entitiesJson = serializeEntities();

		std::ofstream file(filePath);

		if (!file.is_open())
		{
			std::cout << "Can't save entities as levels folder/file is not found \n";
			return false;
		}

		file << std::setw(4) << entitiesJson;
		file.close();


#ifndef NDEBUG
		// Create copy inside source folder
		nlohmann::json sourceEntitiesJson = serializeEntities();

		ProjectMetaData& metaData = FikaServers::getGameResourceManager().getProjectMetaData();
		std::string sourceFilePath = metaData.sourcePath + "/" + filePath;

		std::ofstream sourcefile(sourceFilePath);

		if (!sourcefile.is_open())
		{
			std::cout << "Can't save entities as (source) levels folder/file is not found \n";
			return false;
		}

		sourcefile << std::setw(4) << sourceEntitiesJson;
		sourcefile.close();
#endif

		return true;
	}

	bool ECSManager::loadEntities(const char* filePath)
	{
		// Read json
		std::ifstream file(filePath);
		if (!file.is_open())
		{
			std::cout << "Failed to load level \n";
			return false;
		}

		// Parse data
		nlohmann::ordered_json jsonRes = nlohmann::ordered_json::parse(file);
		file.close();

		// Create entities
		nlohmann::json jsonEntities = jsonRes["entities"];

		for (auto& jsEnt : jsonEntities.items())
		{
			nlohmann::json value = jsEnt.value();
			addEntityFromJson(value);
		}

		return true;
	}
} // namespace FikaEngine
