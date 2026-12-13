#pragma once
#include "core/filemanagement/json.h"

namespace FikaEngine
{
	class FileManager
	{
	public:
		static bool saveJson(const nlohmann::json& data, const char* filePath);
		static bool loadJson(nlohmann::json& data, const char* filePath);
	};
}