#include "tools.h"
#include "weapon.h"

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
