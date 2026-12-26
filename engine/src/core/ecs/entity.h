#pragma once
#include <string>
#include "component.h"

namespace FikaEngine
{
	struct Prefab;

	static unsigned int lastEntityId = 0;

	class Entity
	{
	private:
		unsigned int id = 0;
		std::string name;
		void setId(unsigned int id);
		Prefab* sourcePrefab = nullptr;

	public:
		Entity();
		Entity(std::string name);
		~Entity() {}

		unsigned int getId() const { return id; }
		void setName(std::string name) { this->name = name; }
		std::string getName() { return name; }
		void setSourcePrefab(Prefab* prefab) { sourcePrefab = prefab; }
		Prefab* getSourcePrefab() { return sourcePrefab; }

		ECSComponent* addComponent(unsigned int componentId);
		static nlohmann::json emptyEntityJson();
	};
} // namespace FikaEngine
