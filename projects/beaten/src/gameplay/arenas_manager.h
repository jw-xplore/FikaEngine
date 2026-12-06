#pragma once
#include "../components/arena_component.h"

class ArenasManager
{
private:
	std::vector<ArenaComponent> arenas;
	ArenaComponent* activeArena = nullptr;

public:
	ArenasManager() {}
	~ArenasManager() {}

	void setActiveArena(ArenaComponent* arena) { activeArena = arena; }
};