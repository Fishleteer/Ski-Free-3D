#include "engine/engine.h"
#include <winsimple-audio.hpp>
#include <vector>
#include "assets.h"
#include "creatures.h"

Actor::Actor()
{
	channel = wav.getFreeChannel();
	wav.channel = channel;
}
std::vector<Actor*> actors;

void Behavior::updateBehavior(Map &map,ws::Vec3f &pos)
{
	float dx = target.x - pos.x;
	float dz = target.y - pos.z;
	float dist = std::sqrt(dx*dx + dz*dz);	

	nearTarget = dist < targetRange;
	
	
	if(isNice)
	{
		//flee 
		if(state == "flee")
		{}
		//wander
		if(state == "wander")
		{
			if(nearTarget)
				startFlee(pos);
		}
		//eat
		if(state == "eat")
		{
			
		}
	}
	else
	{
		//chase
		if(state == "chase")
		{}		
		//wander
		if(state == "wander")
		{
			if(nearTarget)
				startChase(pos);
		}
	}

	velocity.x *= 0.9f;
	velocity.z *= 0.9f;
	velocity.y -= gravity;

	pos.x += velocity.x;
	pos.y += velocity.y;
	pos.z += velocity.z;

	map.stayOnMap(pos);
	float ground = map.getHillHeight(pos.x, pos.z);
	if(pos.y <= ground)
	{
		pos.y = ground;
		velocity.y = 0;
	}

	if(process) process();
}

void Behavior::startWander()
{
	if(lastState == state) return;
	
	float timer = (std::rand()%10) + 1;
	process = [&,timer]() mutable
	{
		timer -= 1.f/60.f;		
		if(timer <= 0)
		{
			wanderVec = {float(std::rand()%10)+0.01,float(std::rand()%10)+0.01};
			wanderVec.x /= 5.0f;
			wanderVec.y /= 5.0f;
			
			wanderVec.x -= 1.0f;
			wanderVec.y -= 1.0f;
			timer = (std::rand()%10) + 1;
		}
		else
		{
			velocity.x = wanderVec.x * wanderSpeed;
			velocity.z = wanderVec.y * wanderSpeed;
		}
	};
	
	if(wanderGraphics) wanderGraphics();
	lastState = state;			
}

void Behavior::startFlee(ws::Vec3f &pos)
{
	if(lastState == state) return;
	float timer = 4;
	process = [&,timer]() mutable
	{
		//flee target
		
		float dx = target.x - pos.x;
		float dz = target.y - pos.z;
		float dist = std::sqrt(dx*dx + dz*dz);	
		if(dist < 0.01)
			return;
		
		float desiredX = (dx / dist) * maxSpeed;
		float desiredZ = (dz / dist) * maxSpeed;	
		
		desiredX += (rand()%100 - 50) * 0.01f * noiseAmount;
		desiredZ += (rand()%100 - 50) * 0.01f * noiseAmount;

		velocity.x -= (desiredX - velocity.x) * steerStrength;
		velocity.z -= (desiredZ - velocity.z) * steerStrength;		

		float speed = std::sqrt(velocity.x*velocity.x + velocity.z*velocity.z);
		if(speed > maxSpeed) 
		{
			velocity.x = (velocity.x / speed) * maxSpeed;
			velocity.z = (velocity.z / speed) * maxSpeed;
		}		
		
		if(!nearTarget)
		{
			timer -= 1.f/60.f;
			if(timer <= 0) state = "wander";
		}
		else timer = 4;
	};
	
	if(fleeGraphics) fleeGraphics();	
	lastState = state;
}

void Behavior::startChase(ws::Vec3f &pos)
{
	if(lastState == state) return;
	float timer = 4;
	process = [&,timer]() mutable
	{
		//flee target
		
		float dx = target.x - pos.x;
		float dz = target.y - pos.z;
		float dist = std::sqrt(dx*dx + dz*dz);	
		if(dist < 0.01)
			return;
		
		float desiredX = (dx / dist) * maxSpeed;
		float desiredZ = (dz / dist) * maxSpeed;	
		
		desiredX += (rand()%100 - 50) * 0.01f * noiseAmount;
		desiredZ += (rand()%100 - 50) * 0.01f * noiseAmount;

		velocity.x += (desiredX - velocity.x) * steerStrength;
		velocity.z += (desiredZ - velocity.z) * steerStrength;		

		float speed = std::sqrt(velocity.x*velocity.x + velocity.z*velocity.z);
		if(speed > maxSpeed) 
		{
			velocity.x = (velocity.x / speed) * maxSpeed;
			velocity.z = (velocity.z / speed) * maxSpeed;
		}		
		
		if(!nearTarget)
		{
			timer -= 1.f/60.f;
			if(timer <= 0) state = "wander";
		}
		else timer = 4;
	};
	
	if(chaseGraphics) chaseGraphics();	
	lastState = state;
}

void Mello::init(ws::Vec3f position,Assets &assets,Renderer &renderer)
{		
	pos = position;
	render = renderer.createRender("sprite",position.x,position.y,position.z);
	if(!render || !render->spritePtr) return;
	ws::Sprite &spr = *render->spritePtr;
	
	spr.setTexture(assets.mello.texture);
	currentShift = assets.mello.standing;
	spr.setTextureRect(ws::Shift(currentShift));
	spr.setOrigin(spr.getTextureRect().width/2,spr.getTextureRect().height);
	
	hitRadius = spr.getTextureRect().width * 0.5f;
	hitHeight = spr.getTextureRect().height  * 0.5f;	
	
	state = "wander";
	targetRange = 200;
	
	//this doesn't handle movement. It handles graphics for behaviors.
	wanderGraphics = [&](){
		currentShift = assets.mello.walking;
	};
	fleeGraphics = [&](){
		currentShift = assets.mello.running;
	};
	
	isNice = true;
	startWander();

}

void Mello::update(Map &map,Camera &camera,Assets &assets)
{
	if(!render || !render->spritePtr) return;
	
	target = {camera.x,camera.z};
	
	updateBehavior(map,pos);

	render->x = pos.x;
	render->y = pos.y;
	render->z = pos.z;

	render->spritePtr->setTextureRect(ws::Shift(currentShift));
	
	if(shoot)
	{
		ws::Vec2f s = render->spritePtr->getScale();
		currentShift = assets.mello.running;
		shoot = false;
	}
	
}


