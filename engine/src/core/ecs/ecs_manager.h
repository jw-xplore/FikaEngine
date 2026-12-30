#pragma once
#include <vector>
#include <memory>
#include <map>
#include <glm/glm.hpp>
#include "core/pool_allocator.h"
#include "core/filemanagement/json.h"
#include "core/ecs/entity.h"

namespace FikaEngine
{
	class Transform;

	//class SystemBase;
	class ECSComponent;
	class ComponentUpdater;

	class ECSManager
	{
	private:
		PoolAllocator<Entity> entities = PoolAllocator<Entity>("entities");
		std::vector<ComponentUpdater*> updaters;
		// Tracks which systems is used for component based on matching id
		std::map<unsigned int, ComponentUpdater*> componentIdUpdaters;
		// Entity-Component relation: entity id + component ids list
		std::map<unsigned int, std::vector<ECSComponent*>> entityComponets;

	public:
		ECSManager() {}
		~ECSManager();

		void init();
		void update(float dt);

		int registerUpdaters(ComponentUpdater* system);
		Entity* addEntity(std::string name = "");
		void removeEntity(Entity& entity);
		void clearEntities();
		ECSComponent* addComponent(Entity* entity, unsigned int componentId);
		ECSComponent* findComponent(Entity& entity, unsigned int componentId);
		ECSComponent* findEntityTransformComponent(Entity& entity);
		Transform* findEntityTransform(Entity& entity);

		ComponentUpdater* getUpdater(unsigned int componentId);
		PoolAllocator<Entity>& getEntities() { return entities; }

		nlohmann::json serializeEntity(Entity& entity);
		void addEntityFromJson(nlohmann::json js);
		nlohmann::json serializeEntities();
		nlohmann::json serializeEditorEntities();
		void overrideJsonEntityTransform(nlohmann::json& jsonEntity, glm::mat4& transform);
		Transform& transformFromJsonEntity(nlohmann::json& jsonEntity);
		unsigned int transformComponentIdFromJsonEntity(nlohmann::json& jsonEntity);
		bool saveEntity(Entity& entity, const char* filePath);
		bool saveEntities(const char* filePath);
		bool loadEntities(const char* filePath);
		nlohmann::json prefabOverride(const Prefab& prefab, nlohmann::json overrideEntity);
		nlohmann::json makeEditorAttributesTable();
	};
} // namespace FikaEngine
