#include "tools.h"
#include "weapon.h"
#include "audio.h"
#include "creatures.h"

Tools::Tools()
{
	gun = std::make_unique<Musket>();
}

void Tools::update(Renderer &r3d)
{
	gun->getInput();
	gun->updateGun(r3d);
	
}

void Tools::draw(ws::Window &window)
{
	gun->drawGun(window);
}

void Tools::callCreature(const std::string &sound,const ws::Vec3f &from)
{
	PlayVoice(sound,this);//user sound
	callToCreatures(sound,from,2000);//reply sound for all nearby of that type.
}