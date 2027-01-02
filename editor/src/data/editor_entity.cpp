#include "editor_entity.h"

namespace FikaEditor
{
    void EditorEntity::init(Entity& entity, nlohmann::json entityOverride)
    {
        this->entity = &entity;

        nlohmann::json entityJson = entity.getSourcePrefab()->data;

        if (entityOverride != nullptr)
        {
            entityJson = FikaServers::getECSManager().prefabOverride(*entity.getSourcePrefab(), entityOverride);
        }

        nlohmann::json& componetsJson = entityJson["entity"]["components"];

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
            else if (item.value().is_array())
            {
                //attribute.value = item.value().get<nlohmann::json>();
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

    nlohmann::json EditorEntity::entityToJson()
    {
        nlohmann::json js = nlohmann::json::object();
        nlohmann::json jsonEntity = nlohmann::json::object();
        nlohmann::json jsonComponents = nlohmann::json::array();

        for (auto& comp : components)
        {
            nlohmann::json jsonCmp = nlohmann::json::object();
            jsonCmp["id"] = comp.id;
            bool componentOverriden = false;
            
            for (auto& attribute : comp.attributes)
            {
                if (!attribute.isOverriden)
                {
                    continue;
                }

                EditorEntityValue& value = attribute.value;
                componentOverriden = true;

                if (std::holds_alternative<int>(value))
                {
                    int iVal = std::get<int>(value);
                    jsonCmp[attribute.name] = iVal;
                    continue;
                }

                if (std::holds_alternative<float>(value))
                {
                    float fVal = std::get<float>(value);
                    jsonCmp[attribute.name] = fVal;
                    continue;
                }

                if (std::holds_alternative<bool>(value))
                {
                    bool bVal = std::get<bool>(value);
                    jsonCmp[attribute.name] = bVal;
                    continue;
                }

                if (std::holds_alternative<std::string>(value))
                {
                    std::string s = std::get<std::string>(value);
                    jsonCmp[attribute.name] = s;
                    continue;
                }

                /*
                if (std::holds_alternative<nlohmann::json>(value))
                {
                    nlohmann::json j = std::get<nlohmann::json>(value);

                    // Array
                    if (j.is_array())
                    {
                        jsonCmp[attribute.name] = j;
                    }

                    continue;
                }
                */
            }

            if (componentOverriden)
            {
                jsonComponents.push_back(jsonCmp);
            }
        }

        jsonEntity["components"] = jsonComponents;
        js["entity"] = jsonEntity;
        return js;
    }

    /*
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
    */
}