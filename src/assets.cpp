#include "assets.h"
#include "FlowManager/flow.h"

Assets::Mello::Mello()
{
	standing.add(0,0,60,60);
	standing.loop = true;
	walking.add(60 * 1,0,60,60);
	walking.add(60 * 2,0,60,60);
	running.add(60 * 3,0,60,60);
	running.add(60 * 4,0,60,60);
}

void Assets::init()
{
	ark.addFolder("ASSETS/flows/");
	ark.save("flows.ark");
	ark.open("flows.ark");
	mello.texture.loadFromFile("ASSETS//mello.png");
};