#pragma once
#include "engine/engine.h"
#include "map.h"
#include "player.h"
#include "assets.h"
#include <winsimple-audio.hpp>
#include <vector>



class Actor
{
	public:
	
	Actor();
	
	ws::Wav wav;
	std::string state = "";
	std::vector<std::string> events;

	ws::Timer timer;
	ws::ShiftData currentShift;
	int renderID = 0;
	
	float gravity = 0.5;
    ws::Vec3f velocity = {0,0,0};
    float maxSpeed = 2.0f;
    float wanderSpeed = 0.2f;
	float steerStrength = 0.5f;     // how quickly it turns (lower = more sluggish)
    float noiseAmount = 0.2f;       // random perturbation for inaccuracy
	
	float jumpDelay = 0;
	float maxJumpDelay = 0;
	float hillHeight = 0;
	ws::Vec2f target = {0,0};
	ws::Vec2f wanderVec = {0,0};
	ws::Vec2f mapSize = {4,4};
	
	float sightDist = 200;
	int channel = -1;
	ws::Vec2f scale = {1,1};
	
};

extern std::vector<Actor> actors;

class Behavior
{
	public:
	
	void initBehavior(ws::Vec3f position);
	void updateBehavior(Map &map);
	
	ws::Vec3f pos = {0,0,0};
};

class Mello : public Behavior
{
	public:
	Render *render = nullptr;
	ws::ShiftData shift;
	
	
	void init(ws::Vec3f position,Assets &assets,Renderer &renderer);
	void update(Map &map,Assets &assets);
};
