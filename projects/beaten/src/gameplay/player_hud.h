#pragma once
#include <fika_engine.h>

using namespace FikaEngine;

class PlayerHUD
{
public:
	Canvas* canvas = nullptr;
	UIProgress* hpProgress = nullptr;;

	PlayerHUD() {}
	~PlayerHUD() {}

	void init();
};