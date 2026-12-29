#pragma once

class GameMode
{
public:
	virtual void init() {};
	virtual void update(float dt) {};
	virtual void unload() {};
};