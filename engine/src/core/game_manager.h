#pragma once
#include "core/ecs/entity.h"

namespace FikaEngine
{
	class GameManager
	{
	private:
		Entity* playerEntity;

	public:
		void setPlayerEntity(Entity& player) { playerEntity = &player; }
		Entity& getPlayerEnity() { return *playerEntity; }
	};
}