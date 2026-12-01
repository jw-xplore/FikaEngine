#pragma once
#include "ui_node.h"
#include "core/event.h"

namespace FikaEngine
{
	class UIProgress : public UINode
	{
	private:
		float value = 1.0f;
		float maxValue = 1.0f;

	public:
		UIProgress() {}
		~UIProgress() {}

		void draw() override;
		void setValue(float value) { this->value = value; }
		void setMaxValue(float maxValue) { this->maxValue = maxValue; }

		float getValue() { return value; }
		float getMaxValue() { return maxValue; }
	};
}