#pragma once
#include "winsimple.hpp"
#include "assets.h"
#include <memory>

enum GameState
{
	MAINMENU,
	EQUIPMENU,
	GAMEPLAY,
	OPTIONS,
	TROPHY,
	QUIT,
	STARTBUILDWORLD,
	BUILDWORLD
};

extern GameState gameState;

class GUI
{
	public:
	ws::Texture back;
	ws::Text text;
	ws::Sprite sprite[10];
	
	virtual void init(Assets &assets){};
	virtual void update(){};
	virtual void draw(ws::Window &window){};
};

template<class T> 
void setGUI(std::unique_ptr<GUI> &current, Assets &assets)
{
	current = std::make_unique<T>();
	current->init(assets);
}

class MainMenu : public GUI
{
	public:
	void init(Assets &assets) override;
	void update() override;
	void draw(ws::Window &window) override;
};

