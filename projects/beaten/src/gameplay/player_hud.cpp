#include "player_hud.h"

using namespace FikaEngine;

void PlayerHUD::init()
{
    canvas = &FikaServers::getMainRenderer().addCanvas();

    // Hp bar
    hpProgress = &canvas->addNode<UIProgress>();
    hpProgress->setSize(glm::vec2(200, 24));
    hpProgress->setPosition(glm::vec2(40, 40));
}