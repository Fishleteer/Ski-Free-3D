#pragma once
#include "weapon.h"
#include <string>

class Tools
{
	public:
	std::unique_ptr<Gun> gun;
	
	Tools();
	void update(Renderer &r3d);
	void draw(ws::Window &window);
	
	void callCreature(const std::string &sound, const ws::Vec3f &from);
};
