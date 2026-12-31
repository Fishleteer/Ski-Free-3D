#include "assets.h"
#include "FlowManager/flow.h"

Assets::Mello::Mello()
{
	standing.add(0,0,60,60);
	standing.loop = true;
	walking.delay = 0.2;
	walking.add(60 * 1,0,60,60);
	walking.add(60 * 2,0,60,60);
	walking.loop = true;
	running.add(60 * 3,0,60,60);
	running.add(60 * 4,0,60,60);
	running.delay = 0.1;
	running.loop = true;
	dying.add(60 * 5,0,60,60);
	dying.loop = true;
}

Assets::Cane::Cane()
{
	standing.add(0,0,120,120);
	standing.loop = true;
	walking.delay = 0.5;
	walking.add(0,0,120,120);
	walking.add(120 * 1,120 * 1,120,120);
	walking.add(120 * 2,120 * 2,120,120);
	walking.add(120 * 3,120 * 3,120,120);
	walking.loop = true;
	
}

void Assets::init()
{
	mello.texture.loadFromFile("ASSETS//mello.png");
	lamp.loadFromFile("ASSETS//lamp.png");
	explo.loadFromFile("ASSETS//explo.png");
	mintKiller.loadFromFile("ASSETS//MintKiller.png");
	gage.loadFromFile("ASSETS//gage.png");
	
	mainMenuBack.loadFromFile("ASSETS//menuback.png");
	mainMenuButtons.loadFromFile("ASSETS//menu.png");
	
	candyFont.loadFromFile("ASSETS//candycane.ttf");
};