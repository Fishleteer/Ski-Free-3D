#pragma once
#include "engine/engine.h"
#include "map.h"
#include "player.h"
#include "assets.h"
#include <winsimple-audio.hpp>
#include <vector>
#include <random>


class Actor
{
	public:
	
	Actor();
	
	ws::Wav wav;
	std::vector<std::string> events;

	ws::Timer timer;
	ws::ShiftData currentShift;
	
	
	ws::Vec2f mapSize = {4,4};
	
	int channel = -1;
	ws::Vec2f scale = {1,1};
	
	ws::Vec3f pos = {0,0,0};
	Render *render = nullptr;
	
	bool shoot = false;
	float hitRadius = 0;
	float hitHeight = 0;
	
	bool alive = true;
	
	virtual ~Actor() = default;
	virtual void update(Map &map,Renderer &r3d, Assets& assets) {}
};

extern std::vector<std::unique_ptr<Actor>> actors;

struct ActorDataRef
{
	ws::Vec3f *pos;
	ws::Vec2f size;
	Render *render;
};

class Behavior
{
	public:
	bool isNice = true;
	std::string state = "wander";
	std::string lastState = "";
	ws::Vec3f target = {0,0,0};
	float targetRange = 200;
	bool nearTarget = false;
	
	ws::Vec2f wanderVec = {0,0};
	

	float jumpDelay = 0;
	float maxJumpDelay = 0;	
	
	void updateBehavior(Map &map,Renderer &r3d,ActorDataRef ref);
	void startFlee(ws::Vec3f &pos);
	void startChase(ws::Vec3f &pos);
	void startWander();
	void startDying();
	

	float gravity = 0.5;
    ws::Vec3f velocity = {0,0,0};
	float steerStrength = 0.5f;     // how quickly it turns (lower = more sluggish)
    float noiseAmount = 0.2f;       // random perturbation for inaccuracy
	float walkSpeed = 0.2;
	float runSpeed = 2;
	std::mt19937 gen;
	
	std::function<void()> chaseGraphics,fleeGraphics,eatGraphics,wanderGraphics,dyingGraphics;
	
	std::function<void()> process;
	
	private:
	
	bool seededRandom = false;
	
};


class Mello : public Behavior, public Actor
{
	public:
	
	void init(ws::Vec3f position,Assets &assets,Renderer &renderer);
	void update(Map &map,Renderer &r3d, Assets& assets) override;
	
};

class MintKiller : public Behavior, public Actor
{
	public:
	bool wasOnGround = true;
	float jumpTimer = 0;

	void updateCustomMovement();
	
	void init(ws::Vec3f position,Assets &assets,Renderer &renderer);
	void update(Map &map,Renderer &r3d, Assets& assets) override;
};
