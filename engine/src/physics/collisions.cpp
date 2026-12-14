#include "collisions.h"
#include "physics.h"
#include "core/transform.h"
#include <glm/gtc/matrix_transform.hpp>
#include "core/fika_servers.h"
#include "renderer/renderer.h"
#include "renderer/resources/gpu_resource_manager.h"
#include "renderer/resources/mesh_instance.h"
#include <iostream>
#include <limits>

namespace FikaEngine
{
	nlohmann::json ColliderShape::serialize()
	{
		return nullptr;
	}

	nlohmann::json Sphere::serialize()
	{
		nlohmann::json js = nlohmann::json::object();
		js["type"] = EColliderShapes::ColliderShapeSphere;
		js["radius"] = radius;
		return js;
	}

	nlohmann::json Box::serialize()
	{
		nlohmann::json js = nlohmann::json::object();
		js["type"] = EColliderShapes::ColliderShapeBox;
		js["x"] = volume.x;
		js["y"] = volume.y;
		js["z"] = volume.z;
		return js;
	}

	nlohmann::json Capsule::serialize()
	{
		nlohmann::json js = nlohmann::json::object();
		js["type"] = EColliderShapes::ColliderShapeCapsule;
		js["radius"] = radius;
		js["height"] = height;
		return js;
	}

	CollisionSolver::CollisionSolver()
	{
		
	}

	CollisionSolver::~CollisionSolver()
	{

	}

	void CollisionSolver::init(PoolAllocator<Body>* bodies)
	{
		bodiesRef = bodies;
		size_t size = FikaServers::getPhysicsSolver().getBodiesPoolSize() * 2;
		ongoingOverlaps.init("Bodies overlaps", size);
	}

	void CollisionSolver::update(float dt)
	{
		Contact contact;

		// Sphere checks
		for (size_t a = 0; a < sphereColliders.getUsedAmount(); a++)
		{
			Sphere& sphere = sphereColliders[a];

			// Sphere
			for (size_t b = a + 1; b < sphereColliders.getUsedAmount(); b++)
			{
				Sphere& sphereB = sphereColliders[b];

				if (overlapSphereSphere(sphere, sphereB, &contact))
				{
					resolveContact(*sphere.body, *sphereB.body, contact);
				}
			}

			// Box
			for (size_t b = 0; b < boxColliders.getUsedAmount(); b++)
			{
				Box& box = boxColliders[b];

				if (overlapSphereBox(sphere, box, &contact))
				{
					resolveContact(*sphere.body, *box.body, contact);
				}
			}

			// Capsule
			for (size_t b = 0; b < capsuleColliders.getUsedAmount(); b++)
			{
				Capsule& capsule = capsuleColliders[b];

				if (overlapCapsuleSphere(capsule, sphere, &contact))
				{
					resolveContact(*capsule.body, *sphere.body, contact);
				}
			}
		}

		// Box checks
		for (size_t a = 0; a < boxColliders.getUsedAmount(); a++)
		{
			Box& boxA = boxColliders[a];

			// Box
			for (size_t b = a + 1; b < boxColliders.getUsedAmount(); b++)
			{
				Box& boxB = boxColliders[b];

				if (overlapBoxBox(boxA, boxB, &contact))
				{
					resolveContact(*boxA.body, *boxB.body, contact);
				}
			}

			// Capsule
			for (size_t b = 0; b < capsuleColliders.getUsedAmount(); b++)
			{
				Capsule& capsule = capsuleColliders[b];

				if (overlapCapsuleBox(capsule, boxA, &contact))
				{
					resolveContact(*capsule.body, *boxA.body, contact);
				}
			}
		}

		// Capsule checks
		for (size_t a = 0; a < capsuleColliders.getUsedAmount(); a++)
		{
			Capsule& capsule = capsuleColliders[a];

			// Capsule
			for (size_t b = a + 1; b < capsuleColliders.getUsedAmount(); b++)
			{
				Capsule& capsuleB = capsuleColliders[b];

				if (overlapCapsuleCapsule(capsule, capsuleB, &contact))
				{
					resolveContact(*capsule.body, *capsuleB.body, contact);
				}
			}
		}
	}

	void CollisionSolver::clear()
	{
		sphereColliders.deallocate();
		boxColliders.deallocate();
		capsuleColliders.deallocate();
		bodiesRef->deallocate();
		ongoingOverlaps.deallocate();
	}

	Sphere* CollisionSolver::addSphereCollider(Body& body, float radius)
	{
		// Collider
		Sphere* collider = sphereColliders.allocate();
		collider->body = &body;
		collider->radius = radius;

		body.shape = collider;

		// Debug
		GPUResourceManager& gResourceManager = FikaServers::getGPUResourceManager();
		MeshResource* meshRes = gResourceManager.getMesh(GPUResourceManager::MESH_SPHERE);
		ShaderResource* basicShader = gResourceManager.getShader(GPUResourceManager::SHADER_BASIC);

		MeshInstance* mesh = FikaServers::getDebugRenderer().addMeshInstance(&body.transform.getGlobalTransform(), *meshRes, *basicShader);
		mesh->setCustomScale(glm::vec3(radius));
		debugMeshes[collider] = mesh;

		// Return
		return &sphereColliders[sphereColliders.getUsedAmount() - 1];
	}

	Box* CollisionSolver::addBoxCollider(Body& body, glm::vec3 volume)
	{
		volume *= body.transform.getLocalScale();

		// Collider
		Box* collider = boxColliders.allocate();
		collider->body = &body;
		collider->volume = volume;

		body.shape = collider;

		// Debug
		GPUResourceManager& gResourceManager = FikaServers::getGPUResourceManager();
		MeshResource* meshRes = gResourceManager.getMesh(GPUResourceManager::MESH_CUBE);
		ShaderResource* basicShader = gResourceManager.getShader(GPUResourceManager::SHADER_BASIC);

		MeshInstance* mesh = FikaServers::getDebugRenderer().addMeshInstance(&body.transform.getGlobalTransform(), *meshRes, *basicShader);
		mesh->setCustomScale(glm::vec3(volume));
		debugMeshes[collider] = mesh;

		// Return
		return &boxColliders[boxColliders.getUsedAmount() - 1];
	}

	Capsule* CollisionSolver::addCapsuleCollider(Body& body, float radius, float height)
	{
		// Collider
		Capsule* collider = capsuleColliders.allocate();
		collider->body = &body;
		collider->radius = radius;
		collider->height = height;

		body.shape = collider;

		// Debug
		GPUResourceManager& gResourceManager = FikaServers::getGPUResourceManager();
		MeshResource* meshRes = gResourceManager.getMesh(GPUResourceManager::MESH_CYLINDER);
		ShaderResource* basicShader = gResourceManager.getShader(GPUResourceManager::SHADER_BASIC);

		MeshInstance* mesh = FikaServers::getDebugRenderer().addMeshInstance(&body.transform.getGlobalTransform(), *meshRes, *basicShader);
		mesh->setCustomScale(glm::vec3(radius, height, radius));
		debugMeshes[collider] = mesh;

		return &capsuleColliders[capsuleColliders.getUsedAmount() - 1];
	}

	void CollisionSolver::removeCollider(ColliderShape& collider)
	{
		assert(collider.type != EColliderShapes::None);

		switch (collider.type)
		{
		case EColliderShapes::ColliderShapeSphere: sphereColliders.remove(static_cast<Sphere*>(&collider)); break;
		case EColliderShapes::ColliderShapeBox: boxColliders.remove(static_cast<Box*>(&collider)); break;
		case EColliderShapes::ColliderShapeCapsule: capsuleColliders.remove(static_cast<Capsule*>(&collider)); break;
		}


		FikaServers::getDebugRenderer().removeMeshIntance(*debugMeshes[&collider]);
		debugMeshes.erase(&collider);
	}

	void CollisionSolver::resolveContact(Body& bodyA, Body& bodyB, Contact& contact)
	{
		glm::vec3 reaction = contact.normal * contact.penetration;

		if (bodyA.type == EBodyType::Kinematic && bodyB.type == EBodyType::Static)
		{
			// First kinematic
			if (PhysicsSolver::canCheckCollision(bodyB, bodyA))
			{
				PhysicsSolver::immidiateBodyTranslate(bodyA, reaction);
			}
		}
		else if (bodyA.type == EBodyType::Static && bodyB.type == EBodyType::Kinematic)
		{
			// Second kinematic
			if (PhysicsSolver::canCheckCollision(bodyA, bodyB))
			{
				PhysicsSolver::immidiateBodyTranslate(bodyB, -reaction);
			}
		}
		else if (bodyA.type == EBodyType::Kinematic && bodyB.type == EBodyType::Kinematic)
		{
			// Both kinematic
			if (PhysicsSolver::canCheckCollision(bodyB, bodyA))
			{
				PhysicsSolver::immidiateBodyTranslate(bodyA, reaction * 0.5f);
			}

			if (PhysicsSolver::canCheckCollision(bodyA, bodyB))
			{
				PhysicsSolver::immidiateBodyTranslate(bodyB, -reaction * 0.5f);
			}
		}

		// Callbacks - On enter
		int ordA = bodiesRef->orderOfElement(bodyA);
		int ordB = bodiesRef->orderOfElement(bodyB);
		int contactId = contactFromPair(ordA, ordB);

		if (!ongoingOverlaps[contactId])
		{
			bodyA.onEnterEvent.broadcast(bodyB);
			bodyB.onEnterEvent.broadcast(bodyA);

			ongoingOverlaps[contactId] = true;
		}
	}

	void CollisionSolver::checkCollsionExit(Body& bodyA, Body& bodyB)
	{
		// On leave callback
		int ordA = bodiesRef->orderOfElement(bodyA);
		int ordB = bodiesRef->orderOfElement(bodyB);
		int contactId = contactFromPair(ordA, ordB);

		if (ongoingOverlaps[contactId])
		{
			bodyA.onExitEvent.broadcast(bodyB);
			bodyB.onExitEvent.broadcast(bodyA);
		}

		ongoingOverlaps[contactId] = false;
	}

	bool CollisionSolver::raycast(Contact& outContact, glm::vec3 start, glm::vec3 direction, float lenght, int interactiveLayers)
	{
		float closestDist = std::numeric_limits<float>::max();
		Ray ray = Ray(start, direction, lenght);
		ray.interactiveLayers = interactiveLayers;

		// Sphere checks
		for (size_t a = 0; a < sphereColliders.getUsedAmount(); a++)
		{
			Sphere& sphere = sphereColliders[a];

			if ((ray.interactiveLayers & sphere.body->layers) == 0)
				continue;

			Contact out;

			if (overlapRaySphere(ray, sphere, &out))
			{
				glm::vec3 d = out.point - start;
				float dist2 = glm::dot(d, d);
				if (dist2 < closestDist)
				{
					closestDist = dist2;
					outContact = out;
				}
			}
		}

		// Boxes
		for (size_t a = 0; a < boxColliders.getUsedAmount(); a++)
		{
			Box& box = boxColliders[a];

			if ((ray.interactiveLayers & box.body->layers) == 0)
				continue;

			Contact out;

			if (overlapRayBox(ray, box, &out))
			{
				glm::vec3 d = out.point - start;
				float dist2 = glm::dot(d, d);
				if (dist2 < closestDist)
				{
					closestDist = dist2;
					outContact = out;
				}
			}
		}

		// Capsule
		for (size_t a = 0; a < capsuleColliders.getUsedAmount(); a++)
		{
			Capsule& capsule = capsuleColliders[a];

			if ((ray.interactiveLayers & capsule.body->layers) == 0)
				continue;

			Contact out;

			if (overlapRayCapsule(ray, capsule, &out))
			{
				glm::vec3 d = out.point - start;
				float dist2 = glm::dot(d, d);
				if (dist2 < closestDist)
				{
					closestDist = dist2;
					outContact = out;
				}
			}
		}

		// Hit
		if (closestDist < std::numeric_limits<float>::max())
		{
			FikaServers::getDebugRenderer().addLine(Line(outContact.point, outContact.point + outContact.normal * 2.0f, glm::vec3(1), glm::vec3(0, 0, 1)));
			return true;
		}

		// No hit
		return false;
	}

	bool CollisionSolver::raycastMultiple(std::vector<Contact>& outContacts, glm::vec3 start, glm::vec3 direction, float lenght, int interactiveLayers)
	{
		int contactsSize = outContacts.size();
		Ray ray = Ray(start, direction, lenght);
		ray.interactiveLayers = interactiveLayers;

		// Sphere checks
		for (size_t a = 0; a < sphereColliders.getUsedAmount(); a++)
		{
			Sphere& sphere = sphereColliders[a];

			if ((ray.interactiveLayers & sphere.body->layers) == 0)
				continue;

			Contact out;

			if (overlapRaySphere(ray, sphere, &out))
			{
				outContacts.push_back(out);
			}
		}

		// Boxes
		for (size_t a = 0; a < boxColliders.getUsedAmount(); a++)
		{
			Box& box = boxColliders[a];

			if ((ray.interactiveLayers & box.body->layers) == 0)
				continue;

			Contact out;

			if (overlapRayBox(ray, box, &out))
			{
				outContacts.push_back(out);
			}
		}

		// Capsule
		for (size_t a = 0; a < capsuleColliders.getUsedAmount(); a++)
		{
			Capsule& capsule = capsuleColliders[a];

			if ((ray.interactiveLayers & capsule.body->layers) == 0)
				continue;

			Contact out;

			if (overlapRayCapsule(ray, capsule, &out))
			{
				outContacts.push_back(out);
			}
		}

		// True if any hit found
		return outContacts.size() > contactsSize;
	}

	bool CollisionSolver::overlapSphereSphere(const Sphere& colA, const Sphere& colB, Contact* out)
	{
		glm::vec3 posA = colA.body->transform.getLocalPosition();
		glm::vec3 posB = colB.body->transform.getLocalPosition();

		glm::vec3 d = posA - posB;
		float dist2 = glm::dot(d, d);
		float rsum = colA.radius + colB.radius;
		float rsum2 = rsum * rsum;

		int ordA = bodiesRef->orderOfElement(*colA.body);
		int ordB = bodiesRef->orderOfElement(*colB.body);
		int contactId = contactFromPair(ordA, ordB);

		// No collision
		if (dist2 >= rsum2)
		{
			checkCollsionExit(*colA.body, *colB.body);
			return false;
		}

		float dist = std::sqrt(dist2);
		float penetration = rsum - dist;
		glm::vec3 normal = dist > MIN_DISTANCE ? d / dist : glm::vec3(0, 1, 0);

		if (out)
		{
			out->normal = normal;
			out->penetration = penetration;
			out->point = posB + normal * (colB.radius - penetration * 0.5f); // approx contact on B
		}

		return true;
	}

	bool CollisionSolver::overlapBoxBox(const Box& colA, const Box& colB, Contact* out)
	{
		glm::vec3 posA = colA.body->transform.getLocalPosition();
		glm::vec3 posB = colB.body->transform.getLocalPosition();

		// X
		float leftA = posA.x - colA.volume.x * 0.5f;
		float leftB = posB.x - colB.volume.x * 0.5f;
		float rightA = posA.x + colA.volume.x * 0.5f;
		float rightB = posB.x + colB.volume.x * 0.5f;

		// Y
		float bottomA = posA.y - colA.volume.y * 0.5f;
		float bottomB = posB.y - colB.volume.y * 0.5f;
		float topA = posA.y + colA.volume.y * 0.5f;
		float topB = posB.y + colB.volume.y * 0.5f;

		// Z
		float backA = posA.z - colA.volume.z * 0.5f;
		float backB = posB.z - colB.volume.z * 0.5f;
		float frontA = posA.z + colA.volume.z * 0.5f;
		float frontB = posB.z + colB.volume.z * 0.5f;

		// Compare
		bool isColliding = (
			leftA < rightB && leftB < rightA &&		// X
			bottomA < topB && bottomB < topA &&		// Y
			backA < frontB && backB < frontA		// Z
			);

		// No collision
		if (!isColliding)
		{
			checkCollsionExit(*colA.body, *colB.body);
			return false;
		}

		// Contact
		if (out)
		{
			glm::vec3 d = posA - posB;

			// TODO: Smooth collision at box edges

			// Set normal to allign with one of box sides
			glm::vec3 normal = glm::vec3(d);

			if (d == glm::vec3(0.0f)) {
				normal = glm::vec3(0.0f);
			}
			else {
				glm::vec3 a = glm::abs(d);

				if (a.x >= a.y && a.x >= a.z)      normal = glm::vec3(glm::sign(d.x), 0.0f, 0.0f);
				else if (a.y >= a.x && a.y >= a.z) normal = glm::vec3(0.0f, glm::sign(d.y), 0.0f);
				else                               normal = glm::vec3(0.0f, 0.0f, glm::sign(d.z));
			}

			// Penetration
			glm::vec3 volumeSum = (colA.volume + colB.volume) * 0.5f;
			volumeSum *= normal;

			glm::vec3 dNorm = d * normal;
			float dist = sqrt(glm::dot(dNorm, dNorm));

			double volumeSuml = sqrt(volumeSum.x * volumeSum.x + volumeSum.y * volumeSum.y + volumeSum.z * volumeSum.z);
			float penetration = volumeSuml - dist;
			if (penetration < 0)
				penetration = 0;

			out->normal = normal;
			out->penetration = penetration;
			//out->point = posB + normal * (colB.radius - penetration * 0.5f); // TODO
		}

		return true;
	}

	bool CollisionSolver::overlapSphereBox(const Sphere& colA, const Box& colB, Contact* out)
	{
		glm::vec3 posA = colA.body->transform.getLocalPosition();
		glm::vec3 posB = colB.body->transform.getLocalPosition();

		// Box
		float boxLeft = posB.x - colB.volume.x * 0.5f;
		float boxRight = posB.x + colB.volume.x * 0.5f;
		float boxBottom = posB.y - colB.volume.y * 0.5f;
		float boxTop = posB.y + colB.volume.y * 0.5f;
		float boxBack = posB.z - colB.volume.z * 0.5f;
		float boxFront = posB.z + colB.volume.z * 0.5f;

		// Find closest point
		glm::vec3 closestPoint;

		// x
		if (posA.x > boxRight)		closestPoint.x = boxRight;
		else if (posA.x < boxLeft)	closestPoint.x = boxLeft;
		else						closestPoint.x = posA.x;

		// y
		if (posA.y > boxTop)		closestPoint.y = boxTop;
		else if (posA.y < boxBottom)closestPoint.y = boxBottom;
		else						closestPoint.y = posA.y;

		// z
		if (posA.z > boxFront)		closestPoint.z = boxFront;
		else if (posA.z < boxBack)	closestPoint.z = boxBack;
		else						closestPoint.z = posA.z;

		// Check distance
		glm::vec3 pd = posA - closestPoint;
		float pDist2 = glm::dot(pd, pd);
		float r2 = colA.radius * colA.radius;

		if (pDist2 > r2)
		{
			checkCollsionExit(*colA.body, *colB.body);
			return false;
		}

		if (out)
		{
			glm::vec3 normal;
			glm::vec3 a = glm::abs(pd);

			if (a.x >= a.y && a.x >= a.z)		normal = glm::vec3(glm::sign(pd.x), 0.0f, 0.0f);
			else if (a.y >= a.x && a.y >= a.z)	normal = glm::vec3(0.0f, glm::sign(pd.y), 0.0f);
			else								normal = glm::vec3(0.0f, 0.0f, glm::sign(pd.z));

			out->point = closestPoint;
			out->normal = normal;

			out->penetration = r2 - pDist2;
		}

		return true;
	}

	bool CollisionSolver::overlapCapsuleCapsule(const Capsule& colA, const Capsule& colB, Contact* out)
	{
		glm::vec3 posA = colA.body->transform.getLocalPosition();
		glm::vec3 posB = colB.body->transform.getLocalPosition();

		// Height comparison
		float aHalfHeight = colA.height * 0.5f + colA.radius;
		float aTop = posA.y + aHalfHeight;
		float aBottom = posA.y - aHalfHeight;

		float bHalfHeight = colB.height * 0.5f + colB.radius;
		float bTop = posB.y + bHalfHeight;
		float bBottom = posB.y - bHalfHeight;

		// No height collision?
		if (aBottom > bTop || aTop < bBottom)
		{
			checkCollsionExit(*colA.body, *colB.body);
			return false;
		}

		// Sphere distances check
		glm::vec3 d = posA - posB;
		d.y = 0;
		float dist2 = glm::dot(d, d);
		float rsum = colA.radius + colB.radius;

		// No distance collision?
		if (dist2 > rsum * rsum)
		{
			checkCollsionExit(*colA.body, *colB.body);
			return false;
		}

		// Contact
		if (out)
		{
			float dist = std::sqrt(dist2);
			glm::vec3 normal = dist > MIN_DISTANCE ? d / dist : glm::vec3(0, 1, 0);

			// Hemispheres handling
			float halfHeight = colA.height * 0.5f;
			float yDist = posB.y - posA.y;

			if (abs(yDist) > halfHeight)
			{
				float sphereYDist = abs(yDist) - halfHeight;
				int sign = 1;
				if (yDist < 0)
					sign = -1;

				d.y = sphereYDist * -sign;
				dist = std::sqrt(glm::dot(d, d));

				// Sphere missing eachother
				if (dist > rsum)
				{
					checkCollsionExit(*colA.body, *colB.body);
					return false;
				}

				normal = dist > MIN_DISTANCE ? d / dist : glm::vec3(0, 1, 0);
			}

			float penetration = rsum - dist;

			out->normal = normal;
			out->penetration = penetration;
			out->point = posB + normal * (colB.radius - penetration * 0.5f); // approx contact on B
		}

		return true;
	}

	bool CollisionSolver::overlapCapsuleSphere(const Capsule& colA, const Sphere& colB, Contact* out)
	{
		glm::vec3 posA = colA.body->transform.getLocalPosition();
		glm::vec3 posB = colB.body->transform.getLocalPosition();

		// Sphere distances check
		glm::vec3 d = posA - posB;
		d.y = 0;
		float dist2 = glm::dot(d, d);
		float rsum = colA.radius + colB.radius;

		// No distance collision?
		if (dist2 > rsum * rsum)
		{
			checkCollsionExit(*colA.body, *colB.body);
			return false;
		}

		// Height check
		float halfTotalHeight = colA.height * 0.5f + colA.radius;
		float ctop = posA.y + halfTotalHeight;
		float cbottom = posA.y - halfTotalHeight;

		float stop = posB.y + colB.radius;
		float sbottom = posB.y - colB.radius;

		// No height collision?
		if (cbottom > stop || ctop < sbottom)
		{
			checkCollsionExit(*colA.body, *colB.body);
			return false;
		}

		// Contact
		if (out)
		{
			float dist = std::sqrt(dist2);
			glm::vec3 normal = dist > MIN_DISTANCE ? d / dist : glm::vec3(0, 1, 0);

			// Hemispheres handling
			float halfHeight = colA.height * 0.5f;
			float yDist = posB.y - posA.y;

			if (abs(yDist) > halfHeight)
			{
				float sphereYDist = abs(yDist) - halfHeight;
				int sign = 1;
				if (yDist < 0)
					sign = -1;

				d.y = sphereYDist * -sign;
				dist = std::sqrt(glm::dot(d, d));

				// Sphere missing eachother
				if (dist > rsum)
				{
					checkCollsionExit(*colA.body, *colB.body);
					return false;
				}

				normal = dist > MIN_DISTANCE ? d / dist : glm::vec3(0, 1, 0);
			}

			float penetration = rsum - dist;

			out->normal = normal;
			out->penetration = penetration;
			out->point = posB + normal * (colB.radius - penetration * 0.5f); // approx contact on B
		}

		return true;
	}

	bool CollisionSolver::overlapCapsuleBox(const Capsule& colA, const Box& colB, Contact* out)
	{
		glm::vec3 posA = colA.body->transform.getLocalPosition();
		glm::vec3 posB = colB.body->transform.getLocalPosition();

		// Height comparison
		float halfTotalHeight = colA.height * 0.5f + colA.radius;
		float ctop = posA.y + halfTotalHeight;
		float cbottom = posA.y - halfTotalHeight;

		float boxTop = posB.y + colB.volume.y * 0.5f;
		float boxBottom = posB.y - colB.volume.y * 0.5f;

		// No height collision?
		if (cbottom > boxTop || ctop < boxBottom)
		{
			checkCollsionExit(*colA.body, *colB.body);
			return false;
		}
		// Box
		float boxLeft = posB.x - colB.volume.x * 0.5f;
		float boxRight = posB.x + colB.volume.x * 0.5f;
		float boxFront = posB.z + colB.volume.z * 0.5f;
		float boxBack = posB.z - colB.volume.z * 0.5f;

		// Find closest point
		glm::vec3 closestPoint;

		// x
		if (posA.x > boxRight)		closestPoint.x = boxRight;
		else if (posA.x < boxLeft)	closestPoint.x = boxLeft;
		else						closestPoint.x = posA.x;

		// y
		if (posA.y > boxTop)		closestPoint.y = boxTop;
		else if (posA.y < boxBottom)closestPoint.y = boxBottom;
		else						closestPoint.y = posA.y;

		// z
		if (posA.z > boxFront)		closestPoint.z = boxFront;
		else if (posA.z < boxBack)	closestPoint.z = boxBack;
		else						closestPoint.z = posA.z;

		// Check distance
		glm::vec3 pd = posA - closestPoint;
		pd.y = 0;
		float pDist2 = glm::dot(pd, pd);
		float r2 = colA.radius * colA.radius;

		if (pDist2 > r2)
		{
			checkCollsionExit(*colA.body, *colB.body);
			return false;
		}

		if (out)
		{
			glm::vec3 normal;
			glm::vec3 a = glm::abs(pd);

			if (a.x >= a.y && a.x >= a.z)		normal = glm::vec3(glm::sign(pd.x), 0.0f, 0.0f);
			else if (a.y >= a.x && a.y >= a.z)	normal = glm::vec3(0.0f, glm::sign(pd.y), 0.0f);
			else								normal = glm::vec3(0.0f, 0.0f, glm::sign(pd.z));

			// Hemispheres handling
			float halfHeight = colA.height * 0.5f - colA.radius;
			float yDist = closestPoint.y - posA.y;

			out->penetration = r2 - pDist2;

			if (abs(yDist) > halfHeight)
			{
				float sphereYDist = abs(yDist) - halfHeight;
				int sign = 1;
				if (yDist < 0)
					sign = -1;

				pd.y = sphereYDist * -sign;
				float dist = std::sqrt(glm::dot(pd, pd));

				// Sphere missing eachother
				if (dist > colA.radius)
				{
					checkCollsionExit(*colA.body, *colB.body);
					return false;
				}

				normal = dist > MIN_DISTANCE ? pd / dist : glm::vec3(0, 1, 0);
				out->penetration = colA.radius - dist;
			}

			out->point = closestPoint;
			out->normal = normal;
		}

		return true;
	}

	bool CollisionSolver::overlapRaySphere(const Ray& ray, const Sphere& sphere, Contact* out)
	{
		glm::vec3 spherePos = sphere.body->transform.getLocalPosition();

		// Aim check
		glm::vec3 raySphereD = ray.start - spherePos;
		if (glm::dot(raySphereD, ray.direction) > 0)
			return false;

		float rightPointL = glm::dot(spherePos - ray.start, ray.direction);

		glm::vec3 rightPoint = ray.start + ray.direction * rightPointL;
		
		glm::vec3 rcDist = spherePos - rightPoint; // rightPoint - sphereCenter distance
		float rcDistL = glm::dot(rcDist, rcDist);
		float r2 = sphere.radius * sphere.radius;

		if (rcDistL > r2)
			return false;

		float closetsPointL = sqrt(r2 - rcDistL);
		glm::vec3 closestPoint = rightPoint - ray.direction * closetsPointL;

		glm::vec3 dist = closestPoint - ray.start;
		float d = glm::dot(dist, dist);
		float dsum = sphere.radius * sphere.radius + ray.lenght * ray.lenght;

		if (d > dsum)
			return false;

		//FikaServers::getDebugRenderer().addLine(Line(closestPoint, closestPoint + glm::vec3(0, 4, 0), glm::vec3(1)));

		if (out)
		{
			out->body = sphere.body;
			out->normal = glm::normalize(closestPoint - spherePos);
			out->point = closestPoint;
			out->penetration = ray.lenght - closetsPointL;
		}

		return true;
	}

	bool CollisionSolver::overlapRayBox(const Ray& ray, const Box& box, Contact* out)
	{
		glm::vec3 s = ray.start;
		glm::vec3 e = ray.end();
		glm::vec3 d = e - s;
		glm::vec3 boxPos = box.body->transform.getLocalPosition();

		float boxLeft = boxPos.x - box.volume.x * 0.5f;
		float boxRight = boxPos.x + box.volume.x * 0.5f;
		float boxTop = boxPos.y + box.volume.y * 0.5f;
		float boxBottom = boxPos.y - box.volume.y * 0.5f;
		float boxFront = boxPos.z + box.volume.z * 0.5f;
		float boxBack = boxPos.z - box.volume.z * 0.5f;

		float tEnter = 0.0f;
		float tExit = 1.0f;

		// Slabs 
		if (!updateAxis(s.x, d.x, boxLeft, boxRight, tEnter, tExit))
			return false;

		if (!updateAxis(s.y, d.y, boxBottom, boxTop, tEnter, tExit))
			return false;

		if (!updateAxis(s.z, d.z, boxBack, boxFront, tEnter, tExit))
			return false;

		// Hit check
		bool hit =	(tEnter <= tExit) &&
					(tExit >= 0.0) &&
					(tEnter <= 1.0);

		if (hit && out)
		{
			out->body = box.body;
			out->penetration = tEnter;
			out->point = s + ray.direction * tEnter * ray.lenght;

			glm::vec3 a = glm::abs((out->point - boxPos));
			glm::vec3 normal;

			if (a.x >= a.y && a.x >= a.z)      normal = glm::vec3(glm::sign(d.x), 0.0f, 0.0f);
			else if (a.y >= a.x && a.y >= a.z) normal = glm::vec3(0.0f, glm::sign(d.y), 0.0f);
			else                               normal = glm::vec3(0.0f, 0.0f, glm::sign(d.z));

			out->normal = -normal;
		}

		return hit;
	}

	bool CollisionSolver::overlapRayCapsule(const Ray& ray, const Capsule& capsule, Contact* out)
	{
		glm::vec3 end = ray.end();
		glm::vec3 cPos = capsule.body->transform.getLocalPosition();

		// Infinite cylinder check
		glm::vec2 startXZ = glm::vec2(ray.start.x, ray.start.z);
		glm::vec2 endXZ = glm::vec2(end.x, end.z);
		glm::vec2 cPosXZ = glm::vec2(cPos.x, cPos.z);

		if (!rayCircleCheck(startXZ, endXZ, cPosXZ, capsule.radius))
			return false;

		// Find closest point on Y line
		glm::vec3 dirToCapsule = cPos - ray.start;
		dirToCapsule.y = 0;
		//float lToCapsule = glm::dot(dirToCapsule, dirToCapsule);
		float lToCapsule = glm::length(dirToCapsule);
		float r2 = capsule.radius * capsule.radius;

		glm::vec3 closestPoint = ray.start + ray.direction * (lToCapsule - capsule.radius);

		glm::vec3 normal = closestPoint - cPos;

		// Height check
		float halfBodyHeight = capsule.height * 0.5f - capsule.radius;
		float ctop = cPos.y + halfBodyHeight;
		float cbottom = cPos.y - halfBodyHeight;

		float l2 = ray.lenght * ray.lenght;

		// Is out of capsule height?
		if (closestPoint.y > ctop)
		{
			// Check if in distance of hemispheres
			float yDist = closestPoint.y - ctop;
			closestPoint = ray.start + ray.direction * (lToCapsule - capsule.radius + abs(yDist));
			glm::vec3 dir = glm::vec3(closestPoint.x - ray.start.x, ctop, closestPoint.z - ray.start.z);
			float dist2 = glm::dot(dir, dir);

			if (dist2 > l2)
				return false;
		}
		else if (closestPoint.y < cbottom)
		{
			float yDist = closestPoint.y - cbottom;
			closestPoint = ray.start + ray.direction * (lToCapsule - capsule.radius + abs(yDist));
			glm::vec3 dir = glm::vec3(closestPoint.x - ray.start.x, cbottom, closestPoint.z - ray.start.z);
			float dist2 = glm::dot(dir, dir);

			if (dist2 > l2)
				return false;
		}
		else
		{
			// Cylinder normals
			normal.y = 0;
		}

		// Out
		if (out)
		{
			out->body = capsule.body;
			out->normal = glm::normalize(normal);
			out->point = closestPoint;
			//out->penetration = ray lenght - closet point lenght from start
		}

		return true;
	}

	bool CollisionSolver::rayCircleCheck(glm::vec2 start, glm::vec2 end, glm::vec2 circlePos, float radius)
	{
		glm::vec2 endStart = end - start;
		glm::vec2 direction = glm::normalize(endStart);

		glm::vec2 raySphereD = start - circlePos;
		if (glm::dot(raySphereD, direction) > 0)
			return false;

		float rightPointL = glm::dot(circlePos - start, direction);

		glm::vec2 rightPoint = start + direction * rightPointL;

		glm::vec2 rcDist = circlePos - rightPoint; // rightPoint - sphereCenter distance
		float rcDistL = glm::dot(rcDist, rcDist);
		float r2 = radius * radius;

		if (rcDistL > r2)
			return false;

		float closetsPointL = sqrt(r2 - rcDistL);
		glm::vec2 closestPoint = rightPoint - direction * closetsPointL;

		glm::vec2 dist = closestPoint - start;
		float d = glm::dot(dist, dist);
		float lenght = glm::dot(endStart, endStart);
		float dsum = r2 + lenght;

		return d <= dsum;
	}

	bool CollisionSolver::updateAxis(float sAxis, float dAxis, float minAxis, float maxAxis, float& tEnter, float& tExit)
	{
		const float EPS = 1e-8f;

		if (abs(dAxis) < EPS)
		{
			// Segment parallel to slab planes: must already be inside to intersect.
			return (sAxis >= minAxis && sAxis <= maxAxis);
		}
		
		float t1 = (minAxis - sAxis) / dAxis;
		float t2 = (maxAxis - sAxis) / dAxis;
		float a = fmin(t1, t2);
		float b = fmax(t1, t2);

		tEnter = fmax(tEnter, a);
		tExit = fmin(tExit, b);

		return tEnter <= tExit;
	}

	void CollisionSolver::setupOngoinContacts(const size_t size)
	{
		ongoingOverlaps.deallocate();

		size_t overlapsSize = size * (size - 1) / 2;

		int i = 0;

		for (size_t a = 0; a < size; a++)
		{
			for (size_t b = a + 1; b < size; b++)
			{
				bool* value = ongoingOverlaps.allocate();
				*value = true;
				i++;
			}
		}
	}

	int CollisionSolver::contactFromPair(int bodyIdA, int bodyIdB)
	{
		// Can't test collision with self
		assert(bodyIdA != bodyIdB);

		// A needs to be always smaller
		if (bodyIdA > bodyIdB)
		{
			int temp = bodyIdA;
			bodyIdA = bodyIdB;
			bodyIdB = temp;
		}

		int a = bodyIdA * (2 * bodiesRef->getUsedAmount() - bodyIdA - 1) / 2;
		int b = bodyIdB - bodyIdA - 1;

		if (a + b < 0)
		{
			int idk = 5;
		}

		return a + b;
	}
} // namespace FikaEngine
