#pragma once
#include "glm/glm.hpp"
#include <vector>
#include <memory>
#include <string>
#include "collisions.h"
#include "core/pool_allocator.h"
#include "core/transform.h"
#include "core/event.h"

namespace FikaEngine
{
	struct ColliderShape;

	enum EBodyType
	{
		Static,
		Kinematic,
		Trigger,
	};

	enum EAxes
	{
		X = 1,
		Y = 2,
		Z = 4,
	};

	struct Body
	{
		int id;
		unsigned int tag = 0;
		unsigned char layers = 1;
		unsigned char interactiveLayers = 1; // Enables collisions with objects in matching layers
		EBodyType type = EBodyType::Kinematic;
		Transform transform;

		glm::vec3 velocity = glm::vec3(0.0f);
		glm::vec3 acceleration = glm::vec3(0.0f);
		float drag = 0;

		EAxes freezeMovement = (EAxes)0;
		EAxes freezeRotation = (EAxes)0; // TODO: Add rotation freeze into force calculation and collisions
		ColliderShape* shape = nullptr;

		// Callbacks
		Event<void(Body&)> onEnterEvent;
		Event<void(Body&)> onExitEvent;
	};

	class PhysicsSolver
	{
	private:
		CollisionSolver collisionsSolver;

		PoolAllocator<Body> bodies = PoolAllocator<Body>("Physics bodies");
		std::vector<std::string> tags;
		std::vector<std::string> layers;

		std::map<Body*, Entity*> bodiesOwners;

		const char* const DEFAULT_TAG = "Default";
		const char* const DEFAULT_LAYER = "Default";
		const char* const PLAYER_LAYER = "Player";

		void applyBodyForces(Body& body, float dt);

	public:
		PhysicsSolver();
		~PhysicsSolver();

		void init();
		void update(float dt);
		void clear();

		Body& addBody(Entity& owner);
		void removeBody(Body& body);
		Entity* getBodyEntity(Body& body);
		size_t getBodiesPoolSize() { return bodies.getSize(); }
		unsigned int getBodyOrder(Body& body) { return bodies.orderOfElement(body); }

		CollisionSolver& getCollisionSolver() { return collisionsSolver; }

		int findTagId(std::string tag);
		int setTag(int position, std::string tag) { tags[position] = tag; }
		std::string getTagName(int position) { return tags[position]; }
		static bool canCheckCollision(const Body& body, const Body& target);

		void setLayerNameById(std::string name, unsigned int id);
		void setLayerNameByBit(std::string name, unsigned int bit);
		unsigned int getLayerNameBit(std::string name);
		unsigned int getAllLayersSum();

		bool bodyHasLayer(Body& body, std::string name);
		void addBodyLayer(Body& body, std::string name);
		void removeBodyLayer(Body& body, std::string name);
		void addBodyInteractiveLayer(Body& body, std::string name);
		void removeBodyInteractiveLayer(Body& body, std::string name);

		static void applyForce(Body& body, const glm::vec3& force);
		static void bodyFreezeMovement(Body& body, bool x, bool y, bool z);
		static void bodyFreezeRotation(Body& body, bool x, bool y, bool z);
		static void immidiateBodyTranslate(Body& body, const glm::vec3& translation);
	};
} // namespace FikaEngine
