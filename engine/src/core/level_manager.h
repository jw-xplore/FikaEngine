#pragma once
#include <map>
#include <string>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <system_error>
#include "core/filemanagement/json.h"
#include "game_mode.h"

namespace FikaEngine
{
	struct Level
	{
		GameMode* gameMode = nullptr;
		std::string filePath = "";
		nlohmann::json data = "";
	};

	class LevelManager
	{
	private:
		Level* currentLevel = nullptr;
		std::map<std::string, Level> levels;

		void clearLevel();

	public:
		LevelManager() {}
		~LevelManager();

		bool addLevel(std::string name, std::string path, GameMode* gameMode);
		bool loadLevel(std::string name);
		void reloadCurrentLevel();
		void useLevel(std::string name);

		void updateCurrentLevel(float dt);

		Level* getCurrentLevel() { return currentLevel; }
	};
}