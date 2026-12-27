#include "entity.h"
#include <iostream>
#include "core/fika_servers.h"

namespace FikaEngine
{
	Entity::Entity()
	{
		lastEntityId++;
		setId(lastEntityId);
	}

	Entity::Entity(std::string name)
	{
		lastEntityId++;
		setId(lastEntityId);
		this->name = name;
	}

	void Entity::setId(unsigned int id)
	{
		if (id == 0)
		{
			std::cout << "Error: Setting entity id to 0 (" << this->id << ")\n";
			return;
		}

		if (this->id != 0)
		{
			std::cout << "Error: Attempting to set id of existing entity (" << this->id << ")\n";
			return;
		}

		this->id = id;
	}

	ECSComponent* Entity::addComponent(unsigned int componentId)
	{
		return FikaServers::getECSManager().addComponent(this, componentId);
	}

	nlohmann::json Entity::emptyEntityJson()
	{
		nlohmann::json jsonEntity = nlohmann::json::object();
		jsonEntity["entity"] = nlohmann::json::object();
		jsonEntity["entity"]["components"] = nlohmann::json::array();
		jsonEntity["entity"]["name"] = "";
		jsonEntity["entity"]["prefab"] = "";

		return jsonEntity;
	}

} // namespace FikaEngine
