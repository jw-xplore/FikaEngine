#pragma once
#include <fika_engine.h>

using namespace FikaEngine;

class GameModeMenu : public GameMode
{
private:
	Canvas* menuCanvas;
	UIButton* playBtn;
	UIButton* quitBtn;

public:
	GameModeMenu() {}
	~GameModeMenu() {}

	void init() override;
	void update(float dt) override;
	void unload() override;
};