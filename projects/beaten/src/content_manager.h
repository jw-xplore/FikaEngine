#pragma once
#include <glm/glm.hpp>
#include <fika_engine.h>
#include <initializer_list>
#include "core/ecs/entity.h"

using namespace FikaEngine;

class ContentManager
{
private:

public:
	ContentManager();
	~ContentManager();

	Entity* planeEnt = nullptr;

	void init();
	void makePrefabs(std::initializer_list<Entity*> entities);

	static Entity& createPlayer(glm::vec3 position);
	static Entity& createGround(glm::vec3 position, glm::vec2 scale);
	static Entity& createWall(glm::vec3 position, bool solid = true);
	static Entity& createHouse(glm::vec3 position);
	static Entity& createEnemy(glm::vec3 position);
	static Entity& createArena(glm::vec2 position, glm::vec2 size);
	static Entity& createWave(int arenaId, int order, int spawnCount);
};