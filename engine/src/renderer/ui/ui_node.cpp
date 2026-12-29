#include "ui_node.h"
#include "core/fika_servers.h"

namespace FikaEngine
{
	UINode::UINode()
	{
	}

	UINode::UINode(glm::vec2 position, glm::vec2 size, float rotation):
		position(position),
		size(size),
		rotation(rotation)
	{
	}

	UINode::~UINode()
	{

	}

	glm::mat3 UINode::transformMatrix()
	{
		glm::mat3 transform = glm::mat3(1.0f);

		// Size
		transform[0][0] *= size.x;
		transform[1][1] *= size.y;

		// Position
		transform[0][2] += position.x;
		transform[1][2] += position.x;

		return transform;
	}

	void UINode::drawWindow(int canvasId, int order)
	{
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
		ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f); // optional

		ImGui::SetNextWindowPos(ImVec2(position.x, position.y));
		ImGui::SetNextWindowSize(ImVec2(size.x, size.y));

		std::string name = "Canvas" + std::to_string(canvasId) + "_w" + std::to_string(order);

		ImGui::Begin(name.c_str(), nullptr,
			ImGuiWindowFlags_NoDecoration |
			ImGuiWindowFlags_NoBackground |
			ImGuiWindowFlags_NoSavedSettings);

		draw();

		ImGui::End();

		ImGui::PopStyleVar(2);
	}
}