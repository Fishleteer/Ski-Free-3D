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
	ws::Vec2f dir{0.f, 0.f};
	
	float walkSpeed = 2;
	float runSpeed = 4;
	float speed = 2;
	
	void init(Assets &assets);
	void update(Renderer &renderer,ws::Window &window,Map &map);
	void draw(ws::Window &window);
	void getInput(Camera &camera);
	void look(Camera &camera, ws::Window &window);
};

#endif