#include "file_manager.h"
#include <fstream>
#include <iostream>

namespace FikaEngine
{
	bool FileManager::saveJson(const nlohmann::json& data, const char* filePath)
	{
		std::ofstream file(filePath);

		if (!file.is_open())
		{
			std::cout << "saveJson - Fail to open file at: '" << filePath << "'\n";
			return false;
		}

		file << std::setw(4) << data;
		file.close();
		return true;
	}

	bool FileManager::loadJson(nlohmann::json& data, const char* filePath)
	{
		std::ifstream file(filePath);
		if (!file.is_open())
		{
			std::cout << "loadJson - Fail to open file at: '" << filePath << "'\n";
			return false;
		}

		data = nlohmann::ordered_json::parse(file);
		file.close();
		return true;
	}
}