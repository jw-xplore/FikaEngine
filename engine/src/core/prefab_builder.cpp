#include "prefab_builder.h"
#include "core/filemanagement/file_manager.h"
#include "core/game_resource_manager.h"
#include "fika_servers.h"

namespace FikaEngine
{
	PrefabBuilder::PrefabBuilder(std::string name)
	{
		object.name = name;
	}

	PrefabBuilder& PrefabBuilder::setPrefabName(std::string name)
	{
		object.name = name;
		return *this;
	}

	PrefabBuilder& PrefabBuilder::addComponent(ECSComponent* component)
	{
		object.components.push_back(component);
		return *this;
	}
	
	void PrefabBuilder::makePrefabJson(const char* filePath)
	{
		// Serialize json
		nlohmann::json js = nlohmann::json::object();

		nlohmann::json jsonEntity = nlohmann::json::object();
		nlohmann::json jsonComponents = nlohmann::json::array();

		for (ECSComponent*& comp : object.components)
		{
			nlohmann::json jsonCmp = comp->serialize();
			jsonComponents.push_back(jsonCmp);
		}

		jsonEntity["name"] = object.name;
		jsonEntity["components"] = jsonComponents;

		js["entity"] = jsonEntity;

		// Save
		FileManager::saveJson(js, filePath);

#ifndef NDEBUG
		// Create copy inside source folder
		ProjectMetaData& metaData = FikaServers::getGameResourceManager().getProjectMetaData();
		std::string sourceFilePath = metaData.sourcePath + "/" + filePath;

		FileManager::saveJson(js, sourceFilePath.c_str());
#endif
	}
}