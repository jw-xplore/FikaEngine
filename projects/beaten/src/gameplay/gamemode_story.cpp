#include "gamemode_story.h"

void GameModeStory::init()
{

}

void GameModeStory::update(float dt)
{
	// Test back to menu
	if (FikaServers::getInputManager().isKeyPressed(Key::Escape))
	{
		FikaServers::getLevelManager().loadLevel("menu");
	}
}

void GameModeStory::setCurrentArena(ArenaComponent* arena)
{
	currentArena = arena;
}