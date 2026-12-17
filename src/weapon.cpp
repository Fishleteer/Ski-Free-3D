#include <engine.h>
#include "FlowManager/pixrun.h"
#include "FlowManager/flow.h"
#include "weapon.h"
#include "input.h" 
#include "creatures.h"
#include <winsimple-audio.hpp>

void Gun::initGun(std::string name)
{
    this->name = name;
    showGun();                    
    sprite.setTexture(flow.getCanvas(), true);
    sprite.setScale(2, 2);
}

void Gun::showGun()
{
	std::string cmd = "ASSETS/flows/guns/" + name + "Show.flow";
    flow.stop();
	if(!flow.openFromFile(cmd))
	{std::cerr << "Failed to load flow (" << cmd << ")\n";return;}
    flow.start(0.05);
}

void Gun::hideGun()
{
	std::string cmd = "ASSETS/flows/guns/" + name + "Hide.flow";
    flow.stop();
	if(!flow.openFromFile(cmd))
	{	std::cerr << "Failed to load flow (" << cmd << ")\n";return;}
    flow.start(0.05);
}

void Gun::getInput()
{
    if(Input::Mouse(ws::Mouse::Right,true))
	{
		if(!hiding)
        {
			hideGun();
			hiding = true;
		}
		else
		{
			showGun();
			hiding = false;
		}
    }
    if(Input::Mouse(ws::Mouse::Left,true))
		shoot = true;
}

void Gun::updateGun(Renderer &renderer)
{

    flow.update();
	sprite.setTexture(flow.getCanvas());
    stable = (flow.getState() == "stopped");

    if(shoot) 
	{
        onShoot(renderer);
        shoot = false;
    }
}

void Gun::drawGun(ws::Window &window)
{
    sprite.drawBlend(window.backBuffer);
}


Musket::Musket()
{
	initGun("musket");
	aimX = 240 * 2;
	aimY = 115 * 2;
}

void Musket::onShoot(Renderer &renderer)
{
	//musket specific firing only. All other gun stuff already ran in Gun::updateGun();
	
	//play sound
	ws::Wav wav;
	wav.PlayFree("ASSETS//gunshot.mp3",wav.getFreeChannel(),false);
	
	//shoot animation
	//...

	//detect hit
	Camera &camera = renderer.camera;
	ws::Vec3f origin(camera.x,camera.y,camera.z);
	ws::Vec3f target = camera.unproject(aimX,aimY,camera.visible);//getting the furthest point possible.
	
	//step along the ray to that point and find a render.
	Render* hit = Ray::castRay(renderer,origin,camera.visible,target);

	if(!hit) return;
	
	for(auto& c : actors)
	{
		if(c->render == hit && c->alive)
		{
			c->shoot = true;
			break;
		}
	}	
}