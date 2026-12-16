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

void Gun::updateGun(Camera &camera)
{

    flow.update();
	sprite.setTexture(flow.getCanvas());
    stable = (flow.getState() == "stopped");

    if(shoot) 
	{
        onShoot(camera);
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

void Musket::onShoot(Camera &camera)
{
	//musket specific firing only. All other gun stuff already ran in Gun::updateGun();
	
	//play sound
	ws::Wav wav;
	wav.PlayFree("ASSETS//gunshot.mp3",wav.getFreeChannel(),false);
	
	//shoot animation
	//...
	
	//detect hit
	ws::Vec3f dir = {
		(float)(camera.cosPitch * camera.sinYaw),
		(float)(camera.sinPitch),
		(float)(camera.cosPitch * camera.cosYaw)
	};
	ws::Vec3f origin = {(float)camera.x,(float)camera.y,(float)camera.z };
	
	const float MAX_RANGE  = camera.visible;
	
	Actor* best  = nullptr;
	float bestT = MAX_RANGE;
		
	for(auto& c : actors)
	{
		if(!c->render || !c->render->spritePtr || !c->alive) continue;

		float sx, sy, scale;
		if(!camera.project(c->pos.x, c->pos.y, c->pos.z, sx, sy, scale)) continue;

		float depth = camera.perspective / scale;
		if(depth > bestT) continue;

		auto* s = c->render->spritePtr;

		// on-screen size of the sprite
		float w = s->getTextureRect().width * std::abs(s->getScale().x);
		float h = s->getTextureRect().height * std::abs(s->getScale().y);

		// fraction trimmed from each side
		const float PAD_X = 0.1f;
		const float PAD_Y = 0.1f;

		// (sx, sy) is bottom center
		float halfW  = w * (0.5f - PAD_X);
		float top    = sy - h * (1.0f - PAD_Y);
		float bottom = sy - h * PAD_Y;

		if(std::abs(aimX - sx) <= halfW && aimY >= top && aimY <= bottom)
		{
			bestT = depth;
			best  = c.get();
		}
	}
	
	if(best)
	{
		best->shoot = true;
	}
	shoot = false;
}