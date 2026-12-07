#include <engine.h>
#include "assets.h"
#include "weapon.h"


void Gun::initGun(std::string name, Assets &assets)
{
    this->ark  = &assets.ark;  
    this->name = name;
    showGun();                    
    sprite.setTexture(flow.getCanvas(), true);
    sprite.setScale(2, 2);
}

void Gun::showGun()
{
	flow.getCanvas().create(1,1);
    if(!ark) return;
    std::string cmd = "guns/" + name + "Show.flow";
    if(!flow.open(cmd, *ark))
		std::cerr << "Failed to load flow (" << cmd << ")\n";
    flow.start();
}

void Gun::hideGun()
{
	flow.getCanvas().create(1,1);
    if(!ark) return;
	std::string cmd = "guns/" + name + "Hide.flow";
    if(!flow.open(cmd, *ark))
		std::cerr << "Failed to load flow (" << cmd << ")\n";
    flow.start();
}

void Gun::updateGun()
{
    if(!ark) return;

    const bool nowRight = ws::Global::getButton(ws::Mouse::Right);
    const bool nowLeft  = ws::Global::getButton(ws::Mouse::Left);

    if(nowRight && !lastRight) {
        hiding = !hiding;
        hiding ? hideGun() : showGun();
    }
    if(nowLeft && !lastLeft)
        shoot = true;

    lastRight = nowRight;
    lastLeft  = nowLeft;

    flow.update();
	sprite.setTexture(flow.getCanvas(), true);
    stable = (flow.getState() == "stopped");

    if(shoot) 
	{
        onShoot();
        shoot = false;
    }
}

void Gun::drawGun(ws::Window &window)
{
    window.draw(sprite);
}


Musket::Musket(Assets &assets)
{
    initGun("musket", assets);
}

void Musket::onShoot()
{
	//musket specific firing only. All other gun stuff already ran in Gun::updateGun();
}