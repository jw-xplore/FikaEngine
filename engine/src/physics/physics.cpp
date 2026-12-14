#include "physics.h"
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>

namespace FikaEngine
{
	void PhysicsSolver::applyForce(Body& body, const glm::vec3& force)
	{
		body.velocity += force;
	}

	void PhysicsSolver::bodyFreezeMovement(Body& body, bool x, bool y, bool z)
	{
		body.freezeMovement = (EAxes)0;

		if (x)
			body.freezeMovement = (EAxes)(body.freezeMovement | EAxes::X);
		if (y)
			body.freezeMovement = (EAxes)(body.freezeMovement | EAxes::Y);
		if (z)
			body.freezeMovement = (EAxes)(body.freezeMovement | EAxes::Z);
	}

	void PhysicsSolver::bodyFreezeRotation(Body& body, bool x, bool y, bool z)
	{
		body.freezeRotation = (EAxes)0;

		if (x)
			body.freezeRotation = (EAxes)(body.freezeRotation | EAxes::X);
		if (y)
			body.freezeRotation = (EAxes)(body.freezeRotation | EAxes::Y);
		if (z)
			body.freezeRotation = (EAxes)(body.freezeRotation | EAxes::Z);
	}

	void PhysicsSolver::immidiateBodyTranslate(Body& body, const glm::vec3& translation)
	{
		float x = translation.x;
		float y = translation.y;
		float z = translation.z;

		// Ignore freezed axes
		EAxes xTest = (EAxes)(EAxes::X & body.freezeMovement);
		EAxes yTest = (EAxes)(EAxes::Y & body.freezeMovement);
		EAxes zTest = (EAxes)(EAxes::Z & body.freezeMovement);

		if (xTest == EAxes::X)
			x = 0;

		if (yTest == EAxes::Y)
			y = 0;

		if (zTest == EAxes::Z)
			z = 0;

		glm::vec3 newMove = glm::vec3(x, y, z);
		body.transform.translate(newMove);
	}

	PhysicsSolver::PhysicsSolver()
	{
		tags.resize(16);
		tags[0] = DEFAULT_TAG;

		layers.resize(16);
		layers[0] = DEFAULT_LAYER;
		layers[1] = PLAYER_LAYER;
	}

	PhysicsSolver::~PhysicsSolver()
	{

	}

	void PhysicsSolver::init()
	{
		collisionsSolver.init(&bodies);

		// Layers setup
		layers.reserve(32);

		for (size_t i = 0; i < 32; i++)
		{
			std::string name = "Layer" + i;
			layers.push_back(name);
		}
	}

	void PhysicsSolver::update(float dt)
	{
		for (size_t i = 0; i < bodies.getUsedAmount(); i++)
		{
			Body& body = bodies[i];
			applyBodyForces(body, dt);
		}

		// Collider calculations
		collisionsSolver.update(dt);
	}

	void PhysicsSolver::clear()
	{
		collisionsSolver.clear();

		bodies.deallocate();
		bodiesOwners.clear();
	}

	Body& PhysicsSolver::addBody(Entity& owner)
	{
		Body* body = bodies.allocate();
		int id = bodies.getUsedAmount();
		body->id = id;

		bodiesOwners[body] = &owner;

		// TODO: Make option to call this after all
		collisionsSolver.setupOngoinContacts(bodies.getUsedAmount());

		return bodies[id - 1];
	}

	void PhysicsSolver::applyBodyForces(Body& body, float dt)
	{
		glm::vec3& force = body.velocity;

		// Add velocity
		force += body.acceleration;

		float x = force.x;
		float y = force.y;
		float z = force.z;

		// Ignore freezed axes
		EAxes xTest = (EAxes)(EAxes::X & body.freezeMovement);
		EAxes yTest = (EAxes)(EAxes::Y & body.freezeMovement);
		EAxes zTest = (EAxes)(EAxes::Z & body.freezeMovement);

		if (xTest == EAxes::X)
			x = 0;

		if (yTest == EAxes::Y)
			y = 0;

		if (zTest == EAxes::Z)
			z = 0;

		glm::vec3 newForce = glm::vec3(x, y, z);
		body.transform.translate(newForce * dt);
	}

	void PhysicsSolver::removeBody(Body& body)
	{
		if (body.shape != nullptr)
		{
			collisionsSolver.removeCollider(*body.shape);
		}

		bodiesOwners.erase(& body);
		bodies.remove(&body);
		
		body.onEnterEvent.clearListeners();
		body.onExitEvent.clearListeners();
	}

	Entity* PhysicsSolver::getBodyEntity(Body& body)
	{
		return bodiesOwners[&body];
	}

	int PhysicsSolver::findTagId(std::string tag)
	{
		for (size_t i = 0; i < tags.size(); i++)
		{
			if (tags[i] == tag)
				return i;
		}

		//std::cout << "Tag '" << tag << "' is not used";
		return -1;
	}

	bool PhysicsSolver::canCheckCollision(const Body& body, const Body& target)
	{
		return (body.interactiveLayers & target.layers) != 0;
	}

	void PhysicsSolver::setLayerNameById(std::string name, unsigned int id)
	{
		layers[id] = name;
	}

	void PhysicsSolver::setLayerNameByBit(std::string name, unsigned int bit)
	{
		int id = log2(bit);
		layers[id] = name;
	}

	unsigned int PhysicsSolver::getLayerNameBit(std::string name)
	{
		for (size_t i = 0; i < layers.size(); i++)
		{
			if (layers[i] == name)
			{
				return std::pow(2, i);
			}
		}

		return 0;
	}

	unsigned int PhysicsSolver::getAllLayersSum()
	{
		unsigned number = 0;

		for (size_t i = 0; i < layers.size(); i++)
		{
			number |= (int)std::pow(2, i);
		}

		return number;
	}

	bool PhysicsSolver::bodyHasLayer(Body& body, std::string name)
	{
		return (body.layers & getLayerNameBit(name)) != 0;
	}

	void PhysicsSolver::addBodyLayer(Body& body, std::string name)
	{
		unsigned int bit = getLayerNameBit(name);
		assert(bit != 0);

		body.layers |= bit;
	}
	
	void PhysicsSolver::removeBodyLayer(Body& body, std::string name)
	{
		unsigned int bit = getLayerNameBit(name);
		assert(bit != 0);

		body.layers &= ~bit;
	}

	void PhysicsSolver::addBodyInteractiveLayer(Body& body, std::string name)
	{
		unsigned int bit = getLayerNameBit(name);
		assert(bit != 0);

		body.interactiveLayers |= bit;
	}

	void PhysicsSolver::removeBodyInteractiveLayer(Body& body, std::string name)
	{
		unsigned int bit = getLayerNameBit(name);
		assert(bit != 0);

		body.interactiveLayers &= ~bit;
	}

} // namespace FikaEngine
