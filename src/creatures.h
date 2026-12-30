#pragma once
#include "engine/engine.h"
#include "map.h"
#include "player.h"
#include "assets.h"
#include <vector>
#include <random>


class Actor
{
	public:
	
	Actor();
	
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
	
	float life = 99;
	bool alive = true;
	
	virtual ~Actor() = default;
	virtual void update(Map &map,Renderer &r3d, Assets& assets) {}
	
	std::string callSound;
	float replyTimer = -1.f;
	void updateReply();
	
	virtual bool chasing()   { return false; }
	virtual bool fleeing()   { return false; }
	virtual bool wandering() { return false; }
	virtual bool dying()     { return false; }
	
};

extern void soundToCreatures(std::function<void(Actor &a)> action,const ws::Vec3f &from, float radius);
extern void callToCreatures(const std::string &sound,const ws::Vec3f &from, float radius = 400.f);

extern std::vector<std::unique_ptr<Actor>> actors;

class Behavior : public Actor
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
	
	void updateBehavior(Map &map,Renderer &r3d);
	bool wandering() override;
	bool chasing() override;
	bool fleeing() override;
	bool dying() override;
	//bool eating() override;
	

	float gravity = 0.5;
    ws::Vec3f velocity = {0,0,0};
	float steerStrength = 0.5f;     // how quickly it turns (lower = more sluggish)
    float noiseAmount = 0.2f;       // random perturbation for inaccuracy
	float walkSpeed = 0.2;
	float runSpeed = 2;
	std::mt19937 gen;
	
	
	std::function<void()> process;
	
	float killRange = 0;                  // > 0 makes this creature deadly (triggers the death scene)
    std::function<void()> killGraphics;   // sprite frame for each hop during the death scene
    bool  inDeathScene = false;           // refreshed every tick; custom movement must skip when true
    float hopTimer = 0;
	
	private:
	
	bool seededRandom = false;
	
};


class Gage : public ws::Sprite
{
	private:
	float val = 0;
	float start = 0;
	float total = 0;
	ws::IntRect fullRect = {0,0,0,0};
	ws::IntRect emptyRect = {0,0,0,0};

	public:

	void setRange(float start,float total);
	void setValue(float value);

	void setEmptyRect(ws::IntRect rect);
	void setFullRect(ws::IntRect rect);

	void overlay(ws::Window &window,float x,float y,float scale);
};


class Mello : public Behavior
{
	public:
	
	Assets* assetsPtr = nullptr;
	void init(ws::Vec3f position,Assets &assets,Renderer &renderer);
	void update(Map &map,Renderer &r3d, Assets& assets) override;
	
	bool wandering() override;
	bool fleeing() override;
	bool dying() override;
	
	
};

class MintKiller : public Behavior
{
	public:
	Assets* assetsPtr = nullptr;
	Gage gage;
	bool wasOnGround = true;
	float jumpTimer = 0;

	void updateCustomMovement();
	
	void init(ws::Vec3f position,Assets &assets,Renderer &renderer);
	void update(Map &map,Renderer &r3d, Assets& assets) override;
	
	bool wandering() override;
	bool chasing() override;
	bool dying() override;
	
};
