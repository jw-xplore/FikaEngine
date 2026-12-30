#pragma once
#include "core/ecs/component.h"
#include "core/ecs/component_updater.h"
#include "core/pool_allocator.h"
#include "core/transform.h"

namespace FikaEngine
{
	//-------------------------------------------------------
	// Component
	//-------------------------------------------------------

	/**
	 * @brief 
	 */
	class TransformComponent : public ECSComponent
	{
	private:
		Transform transform;

	public:
		TransformComponent() {}
		static const unsigned int componentId = 2058; // Do not change id
		unsigned int getComponentId() const override { return componentId; }
		void start() override;
		void update(float dt) override;
		nlohmann::json serialize() override;
		void deserialize(nlohmann::json js) override;

		TransformComponent(const glm::vec3& startPos);
		Transform* getTransform() { return &transform; }
	};

	//-------------------------------------------------------
	// System
	//-------------------------------------------------------

	/**
	 * @brief Holds pool of TransformComponent and run updates on them through ECS manager
	 */
	class TransformComponentUpdater : public ComponentUpdater
	{
	private:
		PoolAllocator<TransformComponent> components;

	public:
		TransformComponentUpdater();

		/**
		 * @brief Call once at start to enable TransformComponent pool update.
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
