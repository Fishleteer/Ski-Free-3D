#pragma once
#ifndef PLAYER_H
#define PLAYER_H

#include <cmath>
#include <algorithm>
#include <memory>
#include <engine.h>
#include "map.h"
#include "weapon.h"

class Assets;

class Player
{
	public:
	ws::Vec3f velocity = {0,0,0};
	PointLight *light = nullptr;
	std::unique_ptr<Gun> gun;
	
	void init(Assets &assets);
	void update(Camera &camera,ws::Window &window,Map &map);
	void draw(ws::Window &window);
};

#endif