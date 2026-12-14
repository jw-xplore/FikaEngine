#pragma once
#include "glm/glm.hpp"
#include <memory>
#include "core/pool_allocator.h"
#include "core/filemanagement/json.h"
#include "core/ecs/entity.h"
#include "renderer/resources/mesh_instance.h"

namespace FikaEngine
{
	struct Body;

	enum EColliderShapes
	{
		None = 0,
		ColliderShapeSphere,
		ColliderShapeBox,
		ColliderShapeCapsule
	};

	struct ColliderShape
	{
		Body* body = nullptr;
		EColliderShapes type = EColliderShapes::None;

		virtual nlohmann::json serialize();
	};

	struct Sphere : public ColliderShape
	{
		float radius = 0;

		Sphere() { type = EColliderShapes::ColliderShapeSphere; }
		nlohmann::json serialize() override;
	};

	struct Box : public ColliderShape
	{
		glm::vec3 volume = glm::vec3(0);

		Box() { type = EColliderShapes::ColliderShapeBox; }
		nlohmann::json serialize() override;
	};

	struct Capsule : public ColliderShape
	{
		float radius = 0;
		float height = 0;

		Capsule() { type = EColliderShapes::ColliderShapeCapsule; }
		nlohmann::json serialize() override;
	};

	struct Ray
	{
		glm::vec3 start = glm::vec3(0);
		glm::vec3 direction = glm::vec3(0);
		float lenght = 0;
		unsigned char interactiveLayers = 1;

		Ray(glm::vec3 start, glm::vec3 direction, float lenght): start(start), direction(direction), lenght(lenght)
		{
			if (direction != glm::vec3(0.0f))
				this->direction = glm::normalize(direction);
		}

		inline glm::vec3 end() const { return start + direction * lenght; }
	};

	struct Contact
	{
		Body* body = nullptr;
		glm::vec3 normal = glm::vec3(1,0,0);
		float penetration = 0;
		glm::vec3 point = glm::vec3(0);

		Contact() {}
	};

	const float PENETRATION_MULT = 0.0166f; // TODO: Adjust this with proper behavior and calculation

	class CollisionSolver
	{
	private:
		PoolAllocator<Sphere> sphereColliders = PoolAllocator<Sphere>("Sphere colliders");
		PoolAllocator<Box> boxColliders = PoolAllocator<Box>("Box colliders");
		PoolAllocator<Capsule> capsuleColliders = PoolAllocator<Capsule>("Capsule colliders");

		PoolAllocator<Body>* bodiesRef;
		PoolAllocator<bool> ongoingOverlaps;

		const float targetDt = 1.0f / 60.0f;
		const int SOLVER_ITERATIONS = 3;
		const float MIN_DISTANCE = 1e-6f;

		std::map<ColliderShape*, MeshInstance*> debugMeshes;

	public:
		CollisionSolver();
		~CollisionSolver();

		void init(PoolAllocator<Body>* bodies);
		void update(float dt);
		void clear();

		std::map<ColliderShape*, MeshInstance*>& getDebugMeshes() { return debugMeshes; }

		void resolveContact(Body& bodyA, Body& bodyB, Contact& contact);
		void checkCollsionExit(Body& bodyA, Body& bodyB);

		// Adding colliders
		Sphere* addSphereCollider(Body& body, float radius);
		Box* addBoxCollider(Body& body, glm::vec3 volume);
		Capsule* addCapsuleCollider(Body& body, float radius, float height);

		void removeCollider(ColliderShape& collider);

		// Queries
		bool raycast(Contact& outContact, glm::vec3 start, glm::vec3 direction, float lenght, int interactiveLayers = 1);
		bool raycastMultiple(std::vector<Contact>& outContacts, glm::vec3 start, glm::vec3 direction, float lenght, int interactiveLayers = 1);

		// Collisions
		// Sphere
		bool overlapSphereSphere(const Sphere& colA, const Sphere& colB, Contact* out = nullptr);
		// Box
		bool overlapBoxBox(const Box& colA, const Box& colB, Contact* out = nullptr);
		bool overlapSphereBox(const Sphere& colA, const Box& colB, Contact* out = nullptr);
		// Capsule
		bool overlapCapsuleCapsule(const Capsule& colA, const Capsule& colB, Contact* out = nullptr);
		bool overlapCapsuleSphere(const Capsule& colA, const Sphere& colB, Contact* out = nullptr);
		bool overlapCapsuleBox(const Capsule& colA, const Box& colB, Contact* out = nullptr);

		// Ray check
		bool overlapRaySphere(const Ray& ray, const Sphere& sphere, Contact* out = nullptr);
		bool overlapRayBox(const Ray& ray, const Box& box, Contact* out = nullptr);
		bool overlapRayCapsule(const Ray& ray, const Capsule& capsule, Contact* out = nullptr);

		bool rayCircleCheck(glm::vec2 start, glm::vec2 end, glm::vec2 circlePos, float radius);
		bool updateAxis(float sAxis, float dAxis, float minAxis, float maxAxis, float& tEnter, float& tExit);

		void setupOngoinContacts(const size_t size);
		int contactFromPair(int bodyIdA, int bodyIdB);
	};
} // namespace FikaEngine
