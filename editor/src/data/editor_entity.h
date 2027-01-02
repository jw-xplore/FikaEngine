#pragma once
#include <core/filemanagement/json.h>
#include <variant>
#include <vector>
#include <string>
#include <stdexcept>
#include <fika_engine.h>

using namespace FikaEngine;

namespace FikaEditor
{
	using EditorEntityValue = std::variant<int, float, bool, std::string, nlohmann::json>;

	struct EditorEntityAttribute
	{
		std::string name; 
		EditorEntityValue value;
		bool isOverriden = false;
	};

	struct EditorEntityComponent
	{
		unsigned int id;
		std::vector<EditorEntityAttribute> attributes;
	};

	class EditorEntity
	{
	private:
		Entity* entity = nullptr;
		std::vector<EditorEntityComponent> components;

	public:
		void init(Entity& entity, nlohmann::json entityOverride = nullptr);
		std::vector<EditorEntityAttribute> attributeListFromJson(const nlohmann::json& j);
		nlohmann::json entityToJson();
		std::string valueToString(const EditorEntityValue& value);
		std::vector<EditorEntityComponent>& getComponents() { return components; }
		void debugPrint();
	};
}