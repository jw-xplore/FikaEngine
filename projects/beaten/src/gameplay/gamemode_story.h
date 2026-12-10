#pragma once
#include <fika_engine.h>
#include "../components/arena_component.h"

using namespace FikaEngine;

class GameModeStory : public GameMode
{
private:
	ArenaComponent* currentArena;

public:
	GameModeStory() {}
	~GameModeStory() {}

	void init() override;
	void update(float dt) override;

	void setCurrentArena(ArenaComponent* arena);
};