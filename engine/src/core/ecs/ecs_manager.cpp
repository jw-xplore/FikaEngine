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
#include "core/filemanagement/file_manager.h"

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

	void ECSManager::clearEntities()
	{
		for (auto& updators : componentIdUpdaters)
		{
			updators.second->clear();
		}

		entities.deallocate();
		entityComponets.clear();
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

	ECSComponent* ECSManager::findEntityTransformComponent(Entity& entity)
	{
		// Transform component
		ECSComponent* cmp = componentIdUpdaters[TransformComponent::componentId]->getComponent(entity);
		TransformComponent* transformCmp = static_cast<TransformComponent*>(cmp);
		if (transformCmp)
			return transformCmp;

		// Rigidbody component
		cmp = componentIdUpdaters[RigidBodyComponent::componentId]->getComponent(entity);
		RigidBodyComponent* rbCmp = static_cast<RigidBodyComponent*>(cmp);
		if (rbCmp)
			return rbCmp;

		return nullptr;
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

		std::string prefabPath = "";
		if (entity.getSourcePrefab())
		{
			Prefab* pref = entity.getSourcePrefab();
			prefabPath = pref->path;
		}

		jsonEntity["prefab"] = prefabPath;

		js["entity"] = jsonEntity;
		return js;
	}

	void ECSManager::addEntityFromJson(nlohmann::json js)
	{
		nlohmann::json jsonEntity = js["entity"];
		std::string name = jsonEntity["name"];
		Entity* entity = addEntity(name);

		// Components
		nlohmann::json jsonComponents = jsonEntity["components"];
		int cmpCount = jsonComponents.size();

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

			nlohmann::json jsonEntity = Entity::emptyEntityJson();

			std::string prefabPath = "";

			if (entity.getSourcePrefab())
			{
				// Use prefab
				Prefab* pref = entity.getSourcePrefab();
				prefabPath = pref->path;

				jsonEntity["entity"]["prefab"] = prefabPath;
				jsonEntity["entity"]["name"] = entity.getName();
			}
			else
			{
				// Serialize whole object
				// ...
			}

			// Setup transform
			Transform* transform = findEntityTransform(entity);
			unsigned int transformId = transformComponentIdFromJsonEntity(entity.getSourcePrefab()->data);

			nlohmann::json transformJson = nlohmann::json::object();
			transformJson["id"] = transformId;
			transformJson["transform"] = transform->serialize();
			jsonEntity["entity"]["components"].push_back(transformJson);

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

	Transform& ECSManager::transformFromJsonEntity(nlohmann::json& jsonEntity)
	{
		Transform transform;
		nlohmann::json& jsonComponent = jsonEntity["entity"]["components"];

		for (auto& jsComp : jsonComponent.items())
		{
			unsigned int id = jsComp.value()["id"];
			if (id == TransformComponent::componentId || id == RigidBodyComponent::componentId)
			{
				transform.deserialize(jsComp.value()["transform"]);
				return transform;
			}
		}

		return transform;
	}

	unsigned int ECSManager::transformComponentIdFromJsonEntity(nlohmann::json& jsonEntity)
	{
		nlohmann::json& jsonComponent = jsonEntity["entity"]["components"];

		for (auto& jsComp : jsonComponent.items())
		{
			unsigned int id = jsComp.value()["id"];
			if (id == TransformComponent::componentId || id == RigidBodyComponent::componentId)
			{
				return id;
			}
		}

		return 0;
	}

	bool ECSManager::saveEntity(Entity& entity, const char* filePath)
	{
		nlohmann::json entityJson = serializeEntity(entity);
		bool saved = FileManager::saveJson(entityJson, filePath);

		if (!saved)
		{
			return false;
		}

#ifndef NDEBUG
		// Create copy inside source folder
		ProjectMetaData& metaData = FikaServers::getGameResourceManager().getProjectMetaData();
		std::string sourceFilePath = metaData.sourcePath + "/" + filePath;

		FileManager::saveJson(entityJson, sourceFilePath.c_str());
#endif

		return true;
	}

	bool ECSManager::saveEntities(const char* filePath)
	{
		nlohmann::json entitiesJson = serializeEntities();
		bool saved = FileManager::saveJson(entitiesJson, filePath);

		if (!saved)
		{
			return false;
		}

#ifndef NDEBUG
		// Create copy inside source folder
		ProjectMetaData& metaData = FikaServers::getGameResourceManager().getProjectMetaData();
		std::string sourceFilePath = metaData.sourcePath + "/" + filePath;

		FileManager::saveJson(entitiesJson, sourceFilePath.c_str());
#endif

		return true;
	}

	bool ECSManager::loadEntities(const char* filePath)
	{
		nlohmann::json jsonRes;
		bool loaded = FileManager::loadJson(jsonRes, filePath);

		if (!loaded)
		{
			return false;
		}

		// Create entities
		nlohmann::json jsonEntities = jsonRes["entities"];
		std::string prefabPath = "";

		for (auto& jsEnt : jsonEntities.items())
		{
			nlohmann::json value = jsEnt.value();

			// Try use prefab
			std::string prefabPath = value["entity"]["prefab"];
			if (prefabPath != "")
			{
				Prefab* prefab = FikaServers::getGameResourceManager().getLoadedPrefab(prefabPath);
				nlohmann::json overridenEntity = prefabOverride(*prefab, value);
				std::cout << "overridenEntity: " << overridenEntity << std::endl;
				addEntityFromJson(overridenEntity);

				continue;
			}

			// Use normal entity
			addEntityFromJson(value);
		}

		return true;
	}

	nlohmann::json ECSManager::prefabOverride(const Prefab& prefab, nlohmann::json overrideEntity)
	{
		nlohmann::json jsonEntity = prefab.data;
		nlohmann::json& jsonComponents = jsonEntity["entity"]["components"];
		nlohmann::json& jsonComponentsOverride = overrideEntity["entity"]["components"];

		std::cout << "jsonComponents: " << std::endl << jsonComponents << std::endl;
		std::cout << "jsonComponentsOverride: " << std::endl << jsonComponentsOverride << std::endl;

		for (auto& jsComp : jsonComponents.items())
		{
			for (auto& jsCompOver : jsonComponentsOverride.items())
			{
				// Adjust components of same id
				if (jsComp.value()["id"] == jsCompOver.value()["id"])
				{
					for (auto& jsValueOver : jsCompOver.value().items())
					{
						std::string valueKey = jsValueOver.key();
						jsComp.value()[valueKey] = jsValueOver.value();
					}

					break;
				}


			}
		}

		return jsonEntity;
	}

	nlohmann::json ECSManager::makeEditorAttributesTable()
	{
		nlohmann::json js = nlohmann::json::object();
		nlohmann::json jsonComponents = nlohmann::json::array();

		for (auto& updater : updaters)
		{
			//jsonCmp["id"] = updater->getTargetComponentId();
			ECSComponent* component = updater->getComponentById(0);
			nlohmann::json jsonCmp = component->serialize();
			jsonComponents.push_back(jsonCmp);
		}

		js["components"] = jsonComponents;

		return js;
	}

} // namespace FikaEngine
