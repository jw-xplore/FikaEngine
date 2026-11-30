#pragma once
#include "ui_node.h"
#include "core/event.h"

namespace FikaEngine
{
	class UIButton : public UINode
	{
	private:
		std::string label = "";

	public:
		Event<void(UIButton& button)> onButtonClick;

		UIButton() {}
		~UIButton() {}

		void draw() override;

		void setLabel(std::string label) { this->label = label; }
		std::string getLabel() { return label; }
	};
}