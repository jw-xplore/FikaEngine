#include "rigidbody_component.h"
#include "core/fika_servers.h"
#include "core/ecs/ecs_manager.h"
#include "core/ecs/entity.h"
#include "physics/collisions.h"
#include "core/transform.h"

namespace FikaEngine
{
	const unsigned int RigidBodyComponent::componentId;

	//-------------------------------------------------------
	// Component
	//-------------------------------------------------------

	void RigidBodyComponent::start()
	{
		PhysicsSolver& physics = FikaServers::getPhysicsSolver();
		body = &physics.addBody(*owner);
	}

	void RigidBodyComponent::update(float dt)
	{

	}

	void RigidBodyComponent::onRemove()
	{
		FikaServers::getPhysicsSolver().removeBody(*body);
	}

	nlohmann::json RigidBodyComponent::serialize()
	{
		nlohmann::json js = nlohmann::json::object();
		js["id"] = componentId;

		if (body)
		{
			js["transform"] = body->transform.serialize();
			js["type"] = body->type;
			js["shape"] = body->shape->serialize();
			js["tag"] = body->tag;
			js["layers"] = body->layers;
			js["interactiveLayers"] = body->interactiveLayers;
		}
		else
		{
			js["transform"] = nullptr;
			js["type"] = 0;
			js["shape"] = 0;
			js["tag"] = "";
			js["layers"] = 0;
			js["interactiveLayers"] = 0;
		}

		return js;
	}

	void RigidBodyComponent::deserialize(nlohmann::json js)
	{
		body->type = js["type"];
		body->transform.deserialize(js["transform"]);
		body->tag = js["tag"];
		body->layers = js["layers"];
		body->interactiveLayers = js["interactiveLayers"];

		int shapeType = js["shape"]["type"];
		nlohmann::json shapeJson = js["shape"];

		CollisionSolver& collisions = FikaServers::getPhysicsSolver().getCollisionSolver();

		switch (shapeType)
		{
		case EColliderShapes::ColliderShapeSphere: collisions.addSphereCollider(*body, shapeJson["radius"]); break;
		case EColliderShapes::ColliderShapeBox: collisions.addBoxCollider(*body, glm::vec3(shapeJson["x"], shapeJson["y"], shapeJson["z"])); break;
		case EColliderShapes::ColliderShapeCapsule: collisions.addCapsuleCollider(*body, shapeJson["radius"], shapeJson["height"]); break;
		}
	}

	Transform* RigidBodyComponent::getTransform()
	{
		return &body->transform;
	}

	void RigidBodyComponent::setSphereCollider(float radius)
	{
		FikaServers::getPhysicsSolver().getCollisionSolver().addSphereCollider(*body, radius);
		//FikaServers::getPhysicsSolver().getCollisionSolver().addBoxCollider(*body, glm::vec3(radius * 2));
		//FikaServers::getPhysicsSolver().getCollisionSolver().addCapsuleCollider(*body, 0.5, 1);
	}

	void RigidBodyComponent::setBoxCollider(glm::vec3 volume)
	{
		FikaServers::getPhysicsSolver().getCollisionSolver().addBoxCollider(*body, volume);
	}

	void RigidBodyComponent::setCapsuleCollider(float radius, float height)
	{
		FikaServers::getPhysicsSolver().getCollisionSolver().addCapsuleCollider(*body, radius, height);
	}

	void RigidBodyComponent::setType(EBodyType type)
	{
		body->type = type;
	}

	void RigidBodyComponent::setLayer(std::string name)
	{
		unsigned int id = FikaServers::getPhysicsSolver().getLayerNameBit(name);
		body->layers = id;
	}

	void RigidBodyComponent::addLayer(std::string name)
	{
		FikaServers::getPhysicsSolver().addBodyLayer(*body, name);
	}

	void RigidBodyComponent::removeLayer(std::string name)
	{
		FikaServers::getPhysicsSolver().removeBodyLayer(*body, name);
	}

	void RigidBodyComponent::addInteractiveLayer(std::string name)
	{
		FikaServers::getPhysicsSolver().addBodyInteractiveLayer(*body, name);
	}

	void RigidBodyComponent::addAllInteractiveLayers()
	{
		body->interactiveLayers = FikaServers::getPhysicsSolver().getAllLayersSum();
	}

	void RigidBodyComponent::removeInteractiveLayer(std::string name)
	{
		FikaServers::getPhysicsSolver().removeBodyInteractiveLayer(*body, name);
	}

	//-------------------------------------------------------
	// System
	//-------------------------------------------------------

	RigidBodyComponentUpdater::RigidBodyComponentUpdater()
	{
	}

	void RigidBodyComponentUpdater::init(size_t poolSize)
	{
		RigidBodyComponentUpdater* updater = new RigidBodyComponentUpdater();
		updater->components.init("Rigidbody Components", poolSize);
		updater->targetComponentId = RigidBodyComponent::componentId;

		FikaServers::getECSManager().registerUpdaters(updater);
	}

	void RigidBodyComponentUpdater::update(float dt)
	{
		int size = components.getUsedAmount();

		for (size_t i = 0; i < size; i++)
		{
			components[i].update(dt);
		}
	}

	ECSComponent* RigidBodyComponentUpdater::addComponent()
	{
		return components.allocate();
	}

	void RigidBodyComponentUpdater::removeComponent(ECSComponent& component)
	{
		RigidBodyComponent* casted = static_cast<RigidBodyComponent*>(&component);
		assert(casted != nullptr);
		components.remove(casted);
	}

	void RigidBodyComponentUpdater::clear()
	{
		entityOwnedComponents.clear();
		components.deallocate();
	}

	ECSComponent* RigidBodyComponentUpdater::getComponentById(int id)
	{
		return &components[id];
	}

} // namespace FikaEngine
