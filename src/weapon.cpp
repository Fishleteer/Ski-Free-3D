#include <engine.h>
#include "FlowManager/pixrun.h"
#include "FlowManager/flow.h"
#include "weapon.h"
#include "input.h" 
#include "creatures.h"
#include "audio.h"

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
    if(Input::Mouse(ws::Mouse::Left,true) && !hiding)
		shoot = true;
}

void Gun::updateSmokes(Renderer &renderer)
{
	for(auto it = smokes.begin(); it != smokes.end(); )
	{
		it->flow.update();

		if(it->flow.getState() == "stopped")
		{
			renderer.removeRender(it->render);
			it = smokes.erase(it);
		}
		else
		{
			it->render->spritePtr->setTexture(it->flow.getCanvas());
			++it;
		}
	}
}

void Gun::createSmoke(Renderer &renderer,ws::Vec3f pos)
{
	Smoke smoke;
	if(!smoke.flow.openFromFile("ASSETS//flows//smoke.flow"))   // use your actual path
	{std::cerr << "Failed to load smoke flow\n";return;}
	smoke.flow.start(0.05);

	smoke.render = renderer.createRender("sprite",pos.x,pos.y,pos.z);
	if(!smoke.render || !smoke.render->spritePtr) return;

	smokes.push_back(std::move(smoke));
	smokes.back().render->spritePtr->setTexture(smokes.back().flow.getCanvas(), true);
	smokes.back().render->spritePtr->setOrigin({93,120});
}

void Gun::updateGun(Renderer &renderer)
{
	updateSmokes(renderer);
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
	
	PlayVoice("ASSETS//gunshot.mp3",nullptr);
	
	//shoot animation
	//...
	
	//detect hit
	Camera &camera = renderer.camera;
	ws::Vec3f origin(camera.x,camera.y,camera.z);
	ws::Vec3f target = camera.unproject(aimX,aimY,camera.visible);//getting the furthest point possible.
	
	//step along the ray to that point and find a render.
	Render* hit = Ray::castRay(renderer,origin,camera.visible,target);

	if(!hit) return;
	
	//A little in front of the object so the smoke is visible.
	ws::Vec3f p(hit->x + (camera.x - hit->x)*0.02f,
            hit->y + (camera.y - hit->y)*0.02f,
            hit->z + (camera.z - hit->z)*0.02f);
	createSmoke(renderer,p);
	
	for(auto& c : actors)
	{
		if(c->render == hit && c->alive)
		{				
			c->shoot = true;
			c->life -= damage;
			break;
		}
	}	


	soundToCreatures([](Actor* a)
	{
		if(a->isNice)
			a->fleeing();
		else
			a->chasing();
	},origin,camera.visible);	
}