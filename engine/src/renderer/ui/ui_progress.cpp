#include "ui_progress.h"

namespace FikaEngine
{
	void UIProgress::draw()
	{
		float fraction = value / maxValue;
		ImGui::ProgressBar(fraction, ImVec2(size.x, size.y), "");
	}
}