#pragma once
#include "core/ecs/component.h"
#include <string>
#include <vector>

namespace FikaEngine
{
	struct PrefabBuilderObject
	{
		std::string name;
		std::vector<ECSComponent*> components;
	};

	class PrefabBuilder
	{
	private:
		PrefabBuilderObject object;

	public:
		PrefabBuilder() {}
		PrefabBuilder(std::string name);

		PrefabBuilder& setPrefabName(std::string name);
		PrefabBuilder& addComponent(ECSComponent* component);

		void makePrefabJson(const char* filePath);
	};
}