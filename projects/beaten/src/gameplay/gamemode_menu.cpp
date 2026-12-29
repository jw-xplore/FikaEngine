#include "gamemode_menu.h"

void GameModeMenu::init()
{
	menuCanvas = &FikaServers::getMainRenderer().addCanvas();

	// Play
	playBtn = &menuCanvas->addNode<UIButton>();
	playBtn->setLabel("Play");
	playBtn->setPosition(glm::vec2(20, 20));

	playBtn->onButtonClick.addListener(
		[this](UIButton& button){
			FikaServers::getLevelManager().loadLevel("test");
		}
	);

	// Quit
	quitBtn = &menuCanvas->addNode<UIButton>();
	quitBtn->setLabel("Quit");
	quitBtn->setPosition(glm::vec2(20, 100));

	quitBtn->onButtonClick.addListener(
		[this](UIButton& button) {
			FikaServers::getWindow()->destroy();
		}
	);
}

void GameModeMenu::update(float dt)
{

}

void GameModeMenu::unload()
{
	//FikaServers::getMainRenderer().removeCanvas(*menuCanvas);
	//menuCanvas = nullptr;
}