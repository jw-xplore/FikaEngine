#include "editor_gui.h"
#include "../editor.h"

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

    void EditorGUI::init(Editor* editor)
    {
        this->editor = editor;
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
        EditorEntity& editorEntity = editor->getEditorEntity(entity);

        for (auto& component : editorEntity.getComponents())
        {
            // Display component
            int id = component.id;
            std::string cmpName = "Component " + std::to_string(id);
            ImGui::Text(cmpName.c_str());

            for (auto& attribute : component.attributes)
            { 
                displayAttribute(attribute);
            }
        }
    }

    void EditorGUI::displayAttribute(EditorEntityAttribute& attribute)
    {
        const char* name = attribute.name.c_str();
        EditorEntityValue& value = attribute.value;

        bool valueChanged = false;

        if (std::holds_alternative<int>(value))
        {
            int* iVal = std::get_if<int>(&value);
            valueChanged = ImGui::InputInt(name, iVal, 0.1f);
        }
        else if (std::holds_alternative<float>(value))
        {
            float* fVal = std::get_if<float>(&value);
            valueChanged = ImGui::InputFloat(name, fVal, 0.1f);
        }
        else if (std::holds_alternative<std::string>(value))
        {
            std::string* s = std::get_if<std::string>(&value);
            char* cVal = s->data();
            valueChanged = ImGui::InputText(name, cVal, 256);
        }
        else if (std::holds_alternative<bool>(value))
        {
            bool* bVal = std::get_if<bool>(&value);
            valueChanged = ImGui::Checkbox(name, bVal);
        }

        if (valueChanged)
        {
            attribute.isOverriden = true;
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