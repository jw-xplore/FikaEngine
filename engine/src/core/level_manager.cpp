#include "level_manager.h"
#include "fika_servers.h"

namespace FikaEngine
{
	LevelManager::~LevelManager()
	{
		for (auto level : levels)
		{
			delete level.second.gameMode;
		}

		levels.clear();
	}

	bool LevelManager::addLevel(std::string name, std::string path, GameMode* gameMode)
	{
		if (path != "")
		{
			if (!std::filesystem::exists(path))
			{
				std::cout << "addLevel - failed to find level: " << path << std::endl;
				return false;
			}
		}

		auto it = levels.find(name);
		if (it != levels.end())
		{
			std::cout << "Level: '" << name << "' is used\n";
			return false;
		}

		levels[name] = Level();

		Level& level = levels[name];
		level.filePath = path;
		level.gameMode = gameMode;

		return true;
	}

	bool LevelManager::loadLevel(std::string name)
	{
		auto it = levels.find(name);
		if (it == levels.end())
		{
			std::cout << "Failed to load level: '" << name << "' not found\n";
			return false;
		}

		// Unload previous level
		if (currentLevel && currentLevel->gameMode)
		{
			clearLevel();
			currentLevel->gameMode->unload();
		}

		// Load new level
		currentLevel = &levels[name];

		FikaServers::getECSManager().loadEntities(currentLevel->filePath.c_str());

		if (currentLevel->gameMode)
		{
			currentLevel->gameMode->init();
		}
		else
		{
			std::cout << "Level: '" << name << "' is missing gamemode\n";
		}

		return true;
	}

	void LevelManager::reloadCurrentLevel()
	{
		if (!currentLevel)
		{
			std::cout << "reloadCurrentLevel - Failed to reload level as no current level is selected!" << "/n";
			return;
		}

		for (auto const& level : levels)
		{
			if (&level.second == currentLevel)
			{
				loadLevel(level.first);
				return;
			}
		}
	}

	void LevelManager::useLevel(std::string name)
	{
		auto it = levels.find(name);
		if (it == levels.end())
		{
			std::cout << "Failed to use level: '" << name << "' not found\n";
			return;
		}

		currentLevel = &levels[name];
	}

	void LevelManager::updateCurrentLevel(float dt)
	{
		if (!currentLevel)
		{
			return;
		}

		if (currentLevel->gameMode)
		{
			currentLevel->gameMode->update(dt);
		}
	}

	void LevelManager::clearLevel()
	{
		FikaServers::getMainRenderer().clear();
		FikaServers::getDebugRenderer().clear();
		FikaServers::getECSManager().clearEntities();
		FikaServers::getPhysicsSolver().clear();
	}
}