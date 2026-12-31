#include "editor_gui.h"

namespace FikaEditor
{
    void EditorGUI::projectPanel()
    {
        // TODO
    }

    void EditorGUI::entitiesList()
    {
        // TODO
    }

    void EditorGUI::entityInspector(Entity* entity)
    {
        cursorHover = false;

        // No entity selected
        if (entity == nullptr)
        {
            return;
        }

        ImGui::SetNextWindowPos(ImVec2(400, 20), ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(400, 200));

        std::string title = entityDisplayName(*entity);
        ImGui::Begin(title.c_str());

        // Content

        // Transform
        Transform* transform = FikaServers::getECSManager().findEntityTransform(*entity);
        
        // Position
        ImGui::Text("Position");

        glm::vec3 position = transform->getLocalPosition();
        ImGui::PushItemWidth(100);
        ImGui::InputFloat("pX", &position.x, 0.1f);
        ImGui::SameLine();
        ImGui::InputFloat("pY", &position.y, 0.1f);
        ImGui::SameLine();
        ImGui::InputFloat("pZ", &position.z, 0.1f);

        transform->setPosition(position);

        // Rotation
        ImGui::Text("Rotation");

        glm::vec3 rotation = transform->getLocalRotation();
        ImGui::InputFloat("rX", &rotation.x, 1.0f);
        ImGui::SameLine();
        ImGui::InputFloat("rY", &rotation.y, 1.0f);
        ImGui::SameLine();
        ImGui::InputFloat("rZ", &rotation.z, 1.0f);

        transform->setRotation(rotation);

        // Scale
        ImGui::Text("Scale");

        std::string scaleLockText = "SLock";
        if (consistentScaling)
        {
            scaleLockText = "SUnlock";
        }

        ImGui::SameLine();
 
        if (ImGui::Button(scaleLockText.c_str()))
        {
            consistentScaling = !consistentScaling;
        }

        glm::vec3 scale = transform->getLocalScale();
        if (ImGui::InputFloat("sX", &scale.x, 0.1f))
        {
            if (consistentScaling)
            {
                scale.y = scale.x;
                scale.z = scale.x;
            }
        }

        ImGui::SameLine();
        if (ImGui::InputFloat("sY", &scale.y, 0.1f))
        {
            if (consistentScaling)
            {
                scale.x = scale.y;
                scale.z = scale.y;
            }
        }

        ImGui::SameLine();
        if (ImGui::InputFloat("sZ", &scale.z, 0.1f))
        {
            if (consistentScaling)
            {
                scale.x = scale.z;
                scale.y = scale.z;
            }
        }

        transform->setScale(scale);

        displayEntityComponents(*entity);
        // Content end

        // Hover check 
        if (ImGui::IsWindowHovered() || ImGui::IsWindowFocused())
        {
            cursorHover = true;
        }

        ImGui::End();
    }

    void EditorGUI::displayEntityComponents(Entity& entity)
    {
        nlohmann::json& prefeabJson = entity.getSourcePrefab()->data;
        nlohmann::json& componetsJson = prefeabJson["entity"]["components"];

        for (auto& componentJson : componetsJson.items())
        {
            // Display component
            int id = componentJson.value()["id"];
            std::string cmpName = "Component " + std::to_string(id);
            ImGui::Text(cmpName.c_str());

            for (auto& valueJson : componentJson.value().items())
            {
                // Ignore id
                if (valueJson.key() == "id")
                {
                    continue;
                }

                // Display component values
                displayAttribute(valueJson.key().c_str(), valueJson.value());
            }
        }
    }

    void EditorGUI::displayAttribute(const char* name, nlohmann::json& valueJson)
    {
        if (valueJson.is_number_integer())
        {
            int iVal = valueJson;
            ImGui::InputInt(name, &iVal, 0.1f);
            return;
        }

        if (valueJson.is_number_float())
        {
            float fVal = valueJson;
            ImGui::InputFloat(name, &fVal, 0.1f);
            return;
        }

        if (valueJson.is_string())
        {
            const std::string s = valueJson.get<std::string>();
            char cVal;
            if (!s.empty()) {
                cVal = s[0];
            }

            ImGui::InputText(name, &cVal, 256);
            return;
        }

        if (valueJson.is_boolean())
        {
            bool bVal = valueJson;
            ImGui::Checkbox(name, &bVal);
            return;
        }
    }

    std::string EditorGUI::entityDisplayName(Entity& entity)
    {
        std::string name = entity.getSourcePrefab()->name;
        if (name == "")
        {
            name = "Entity";
        }

        return name + "[" + std::to_string(entity.getId()) + "]";
    }
}