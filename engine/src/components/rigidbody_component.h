#pragma once
#include <glm/glm.hpp>
#include "core/ecs/component.h"
#include "core/ecs/component_updater.h"
#include "core/pool_allocator.h"
#include "physics/physics.h"

namespace FikaEngine
{
	enum EBodyType;
	struct Body;
	class Transform;

	//-------------------------------------------------------
	// Component
	//-------------------------------------------------------

	/**
	 * @brief 
	 */
	class RigidBodyComponent : public ECSComponent
	{
	private:
		Body* body = nullptr;

	public:
		RigidBodyComponent() {}
		static const unsigned int componentId = 7099; // Do not change id
		unsigned int getComponentId() const override { return componentId; }
		void start() override;
		void update(float dt) override;
		void onRemove() override;
		nlohmann::json serialize() override;
		void deserialize(nlohmann::json js) override;

		Body* getBody() { return body; }
		Transform* getTransform();
		void setSphereCollider(float radius);
		void setBoxCollider(glm::vec3 volume);
		void setCapsuleCollider(float radius, float height);
		void setType(EBodyType type);
		void setLayer(std::string name);
		void addLayer(std::string name);
		void removeLayer(std::string name);
		void addAllInteractiveLayers();
		void addInteractiveLayer(std::string name);
		void removeInteractiveLayer(std::string name);
	};

	//-------------------------------------------------------
	// System
	//-------------------------------------------------------

	/**
	 * @brief Holds pool of RigidBodyComponent and run updates on them through ECS manager
	 */
	class RigidBodyComponentUpdater : public ComponentUpdater
	{
	private:
		PoolAllocator<RigidBodyComponent> components = PoolAllocator<RigidBodyComponent>("RigidBody Components");

	public:
		RigidBodyComponentUpdater();

		/**
		 * @brief Call once at start to enable RigidBodyComponent pool update.
		 * Order of init call reflects in which order will updaters be processed.
		 */
		static void init(size_t poolSize);
		void update(float dt) override;
		ECSComponent* addComponent() override;
		void removeComponent(ECSComponent& component) override;
		void clear() override;
		ECSComponent* getComponentById(int id) override;
	};
} // namespace FikaEngine
