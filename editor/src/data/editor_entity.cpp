#include "editor_entity.h"

namespace FikaEditor
{
    void EditorEntity::init(Entity& entity)
    {
        this->entity = &entity;

        nlohmann::json& prefeabJson = entity.getSourcePrefab()->data;
        nlohmann::json& componetsJson = prefeabJson["entity"]["components"];

        for (auto& componentJson : componetsJson.items())
        {
            EditorEntityComponent component;
            component.id = componentJson.value()["id"];
            component.attributes = attributeListFromJson(componentJson.value());

            components.push_back(component);
        }
    }

	std::vector<EditorEntityAttribute> EditorEntity::attributeListFromJson(const nlohmann::json& j)
	{
        std::vector<EditorEntityAttribute> attributes;

        for (const auto& item : j.items())
        {
            if (item.key() == "id")
            {
                continue;
            }

            EditorEntityAttribute attribute;
            attribute.name = item.key();


            if (item.value().is_number_integer())
            {
                attribute.value = item.value().get<int>();
            }
            else if (item.value().is_number_float())
            {
                attribute.value = item.value().get<float>();
            }
            else if (item.value().is_boolean())
            {
                attribute.value = item.value().get<bool>();
            }
            else if (item.value().is_string())
            {
                attribute.value = item.value().get<std::string>();
            }
            else
            {
                std::cout << "Attribute: '" << attribute.name << "' is of unsupported type!" << "/n";
                //throw std::runtime_error("Unsupported JSON value type");
            }

            attributes.push_back(attribute);
        }

        return attributes;
	}

    std::string EditorEntity::valueToString(const EditorEntityValue& value)
    {
        return std::visit([](const auto& item) -> std::string {
            using T = std::decay_t<decltype(item)>;

            if constexpr (std::is_same_v<T, std::string>)
            {
                return item;
            }
            else if constexpr (std::is_same_v<T, bool>)
            {
                return item ? "true" : "false";
            }
            else
            {
                return std::to_string(item);
            }
            }, value);
    }

    void EditorEntity::debugPrint()
    {
        for (auto& comp : components)
        {
            std::cout << "Component: " << comp.id << std::endl;

            for (auto& attribute : comp.attributes)
            {
                std::cout << " - " << attribute.name << ": " << valueToString(attribute.value) << std::endl;
            }
        }
    }
}