#include "engine/engine.h"
#include <vector>
#include "assets.h"
#include "creatures.h"
#include <random>
#include "death.h"
#include "audio.h"

Actor::Actor()
{}
std::vector<std::unique_ptr<Actor>> actors;

void soundToCreatures(std::function<void(Actor* a)> action,const ws::Vec3f &from, float radius)
{
	for(auto &a : actors)
	{
		if(!a || !a->alive) continue;
		if(!action) continue;
		
		float dx = a->pos.x - from.x;
		float dz = a->pos.z - from.z;
		if(dx*dx + dz*dz > radius*radius) continue;
		
		action(a.get());
	}
}

void callToCreatures(const std::string &sound,const ws::Vec3f &from, float radius)
{
	soundToCreatures([&sound](Actor* a)
	{		
		if(a->callSound != sound || a->replyTimer >= 0) return;
		// stagger replies so they don't all play on the same frame
		a->replyTimer = 1.5f + (std::rand()%100) * 0.01f;
	},from,radius);
}

void Actor::updateReply()
{
	if(replyTimer < 0) 
		return;
	if(!alive) 
	{ 
		replyTimer = -1; 
		return; 
	}

	replyTimer -= 1.f/60.f;
	if(replyTimer <= 0)
	{
		replyTimer = -1;
		PlayVoice3D(callSound, pos.x, pos.y, pos.z, this);
		std::cout << "Responding\n"; 
	}
}

void Behavior::updateBehavior(Map &map,Renderer &r3d,ActorDataRef ref)
{
	if(!seededRandom)
	{
		std::random_device rd;
		gen.seed(rd());
		std::uniform_real_distribution<float> randomizer{0.0,1.0f};
		seededRandom = true;
	}
	
	float dx = target.x - ref.pos->x;
	float dz = target.z - ref.pos->z;
	float dist = std::sqrt(dx*dx + dz*dz);

	nearTarget = false;
	if(dist < targetRange)
	{
		ws::Vec3f eye(ref.pos->x, ref.pos->y - ref.size.y * 0.5f, ref.pos->z);
		//in sight if nothing is in the way
		nearTarget = !Ray::castRay(r3d,eye,dist,target,ref.render);
	}	
	
	
	if(isNice)
	{
		//flee 
		if(state == "flee")
		{}
		//wander
		if(state == "wander")
		{
			if(nearTarget)
				startFlee(*ref.pos);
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
				startChase(*ref.pos);
		}
	}

	velocity.x *= 0.9f;
	velocity.z *= 0.9f;
	velocity.y += gravity;

	ref.pos->x += velocity.x;
	ref.pos->y += velocity.y;
	ref.pos->z += velocity.z;

	map.stayOnMap(*ref.pos);
	float ground = map.getHillHeight(ref.pos->x, ref.pos->z);
	if(ref.pos->y >= ground)
	{
		ref.pos->y = ground;
		velocity.y = 0;
	}

	if(process) process();
	if(state == "wander")
		startWander();
}

void Behavior::startWander()
{
	state = "wander";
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
			velocity.x = wanderVec.x * walkSpeed;
			velocity.z = wanderVec.y * walkSpeed;
		}
	};
	
	if(wanderGraphics) wanderGraphics();
	lastState = state;			
}

void Behavior::startFlee(ws::Vec3f &pos)
{
	state = "flee";
	if(lastState == state) return;
	float timer = 4;
	process = [&,timer]() mutable
	{
		//flee target
		
		float dx = target.x - pos.x;//distance between two points 
		float dz = target.z - pos.z;//distance between two points 
		//undo the squareness by getting square root.	
		float dist = std::sqrt(dx*dx + dz*dz);
		//now a literal distance can be checked no matter where the vector is pointing.
		if(dist < 0.01) 
			return;
		
		float desiredX = (dx / dist) * runSpeed;
		float desiredZ = (dz / dist) * runSpeed;
		
		desiredX += (rand()%100 - 50) * 0.01f * noiseAmount;
		desiredZ += (rand()%100 - 50) * 0.01f * noiseAmount;

		velocity.x -= (desiredX - velocity.x) * steerStrength;
		velocity.z -= (desiredZ - velocity.z) * steerStrength;		

		float speed = std::sqrt(velocity.x*velocity.x + velocity.z*velocity.z);
		if(speed > runSpeed) 
		{
			velocity.x = (velocity.x / speed) * runSpeed;
			velocity.z = (velocity.z / speed) * runSpeed;
		}		
		
		if(!nearTarget)
		{
			timer -= 1.f/60.f;
			if(timer <= 0) state = "wander";//this queues a function call in update.
			//Calling the function now would replace the current process while its executing.
		}
		else timer = 4;
	};
	
	if(fleeGraphics) fleeGraphics();	
	lastState = state;
}

void Behavior::startDying()
{
	state = "dying";
	if(lastState == state) return;
	
	process = [](){};
	
	if(dyingGraphics) dyingGraphics();	
	lastState = state;	
}

void Behavior::startChase(ws::Vec3f &pos)
{
	state = "chase";	
	if(lastState == state) return;
	float timer = 4;
	process = [&,timer]() mutable
	{
		//flee target
		
		float dx = target.x - pos.x;
		float dz = target.z - pos.z;
		float dist = std::sqrt(dx*dx + dz*dz);	
		if(dist < 0.01)
			return;
		
		float desiredX = (dx / dist) * runSpeed;
		float desiredZ = (dz / dist) * runSpeed;	
		
		desiredX += (rand()%100 - 50) * 0.01f * noiseAmount;
		desiredZ += (rand()%100 - 50) * 0.01f * noiseAmount;

		velocity.x += (desiredX - velocity.x) * steerStrength;
		velocity.z += (desiredZ - velocity.z) * steerStrength;		

		float speed = std::sqrt(velocity.x*velocity.x + velocity.z*velocity.z);
		if(speed > runSpeed) 
		{
			velocity.x = (velocity.x / speed) * runSpeed;
			velocity.z = (velocity.z / speed) * runSpeed;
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


void Gage::setRange(float start,float total)
{
	this->start = start;
	this->total = total;
}
void Gage::setValue(float value)
{this->val = value;}
void Gage::setEmptyRect(ws::IntRect rect)
{emptyRect = rect;}
void Gage::setFullRect(ws::IntRect rect)
{fullRect = rect;}

void Gage::overlay(ws::Window &window,float x,float y,float scale)
{
	float range = total - start;
	float ratio = range != 0 ? (val - start) / range : 0;
	if(ratio < 0) ratio = 0;
	if(ratio > 1) ratio = 1;

	setOrigin(fullRect.width / 2,fullRect.height);
	setScale(scale,scale);
	setPosition(x,y);

	setTextureRect(emptyRect);
	drawBlend(window.backBuffer);

	int valueWidth = static_cast<int>(fullRect.width * ratio);
	if(valueWidth > 0)
	{
		setTextureRect({fullRect.left, fullRect.top, valueWidth, fullRect.height});
		drawBlend(window.backBuffer);
	}
}


void Mello::init(ws::Vec3f position,Assets &assets,Renderer &renderer)
{	
	callSound = "ASSETS//melloScared0.wav";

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
	wanderGraphics = [this,s = assets.mello.walking](){
		currentShift = s;
	};
	fleeGraphics = [this,s = assets.mello.running](){
		
		static bool soundID = false;
		soundID = !soundID;
		PlayVoice3D("ASSETS//melloScared" + std::to_string(static_cast<int>(soundID)) + ".wav", 
		pos.x, pos.y, pos.z, this);
		currentShift = s;
	};
	dyingGraphics = [this,s = assets.mello.dying](){
		PlayVoice("ASSETS//melloDie.wav",this);
		currentShift = s;
		alive = false;
	};
	
	isNice = true;
	startWander();

}

void Mello::update(Map &map,Renderer &r3d,Assets &assets)
{
	if(!render || !render->spritePtr) return;
	
	SetVoicePosition(this, pos.x, pos.y, pos.z);
	
	target = {r3d.camera.x,r3d.camera.y,r3d.camera.z};
	
	ActorDataRef ref = {&pos,render->spritePtr->getSize(),render};
	updateBehavior(map,r3d,ref);

	render->x = pos.x;
	render->y = pos.y;
	render->z = pos.z;

	render->spritePtr->setTextureRect(ws::Shift(currentShift));
	
	if(shoot)
	{		
		startDying();
		shoot = false;
	}
}


void MintKiller::init(ws::Vec3f position,Assets &assets,Renderer &renderer)
{
	callSound = "ASSETS//roar1.wav";
	
	pos = position;
	
	render = renderer.createRender("sprite",position.x,position.y,position.z);
	if(!render || !render->spritePtr) return;
	ws::Sprite &spr = *render->spritePtr;
	
	spr.setTexture(assets.mintKiller);
	
	spr.setTextureRect({0,0,60,60});
	spr.setOrigin(spr.getTextureRect().width/2,spr.getTextureRect().height);
	
	hitRadius = spr.getTextureRect().width * 0.5f;
	hitHeight = spr.getTextureRect().height  * 0.5f;	
	
	state = "wander";
	targetRange = renderer.camera.visible;
	
	wanderGraphics = [this](){
		this->render->spritePtr->setTextureRect({0,0,60,60});
	};
	chaseGraphics = [](){
		
		if (!IsChannelBusy(CH_MUSIC) || GetChannelPath(CH_MUSIC) != "ASSETS//song1-fast.ogg")
			PlayAudio("ASSETS//song1-fast.ogg", CH_MUSIC, false, true);
	};
	dyingGraphics = [this](){
		this->render->spritePtr->setTextureRect({60*2,0,60,60});
		alive = false;
		
		//channel = wav.getFreeChannel();
		//wav.open("ASSETS//ouchDie.wav",channel,false);
		//wav.play();
		
	};
	
	walkSpeed = runSpeed;
	
	isNice = false;
	startWander();
	
	gage.setEmptyRect({0,0,55,7});
	gage.setFullRect({0,7,55,7});
	gage.setRange(0,100);
	gage.setValue(life);	
	gage.setTexture(assets.gage);
	
	render->customDraw = [this](Render &r, ws::Window &window, float x, float y, float scale)
	{
		r.drawDefault(window, x, y, scale);

		if(alive) gage.overlay(window, x, y - r.spritePtr->getVisualHeight() - 10, scale);
	};
}

void MintKiller::updateCustomMovement()
{
	if(!render || !render->spritePtr)
		return;
	
	runSpeed = 2.8;
	
	SetVoicePosition(this, pos.x, pos.y, pos.z);
	
	jumpTimer -= 1.f/60.f;
	static float roarDelay = 0;
	roarDelay -= 1.f/60.f;
	
	if(jumpTimer <= 0 && wasOnGround)
	{
		if(state == "wander")
		{
			velocity.y = -5;
			jumpTimer = 0.2;
		}
		if(state == "chase")
		{
			static int currentRoar = 1;
			currentRoar = (currentRoar + 1) % 4;
			
			if(roarDelay <= 0)
			{
				
				PlayVoice3D("ASSETS//roar" + std::to_string(currentRoar+1) + ".wav",
				pos.x,pos.y,pos.z,this);
				
				std::uniform_real_distribution<float> randDelay(0.3f, 1.5f);
				roarDelay = randDelay(gen);
			}
			render->spritePtr->setTextureRect({60,0,60,60});
		
			//jump kaotically in differing directions.
			// forward = from the mint toward you
			float fx = target.x - pos.x, fz = target.z - pos.z;
			float len = std::sqrt(fx*fx + fz*fz) + 0.001f;
			fx /= len;
			fz /= len;
			
			std::uniform_real_distribution<float> randSide(-7.0f, 7.0f);
			float side = randSide(gen);
			float forward = runSpeed + 5.0f; // the extra lunge
			
			// (-fz, fx) is sideways to forward
			velocity.x = fx * forward - fz * side;
			velocity.z = fz * forward + fx * side;
			velocity.y = -5;
			
			std::uniform_real_distribution<float> dist(0.0f, 1.0f);
			jumpTimer = dist(gen);
		}
		wasOnGround = false;
	}	
	
	
}

void MintKiller::update(Map &map,Renderer &r3d,Assets &assets)
{
	if(!render || !render->spritePtr) return;
	
	target = {r3d.camera.x,r3d.camera.y,r3d.camera.z};
	
	bool airborne = !wasOnGround;
	float vx = velocity.x, vz = velocity.z;

	ActorDataRef ref = {&pos,render->spritePtr->getSize(),render};
	updateBehavior(map,r3d,ref);

	if(airborne && state == "chase")
	{
		// undo the chase steering when doing a random jump, keep the usual damping
		velocity.x = vx * 0.9f;
		velocity.z = vz * 0.9f;
	}

	render->x = pos.x;
	render->y = pos.y;
	render->z = pos.z;

	
	if(shoot)
	{	
		if(life <= 0)
			startDying();
		shoot = false;
	}

    if(!deathSequence.isFrozen() && state == "chase")
    {
        float dx = static_cast<float>(r3d.camera.x) - pos.x;
        float dz = static_cast<float>(r3d.camera.z) - pos.z;
        float dist = std::sqrt(dx * dx + dz * dz);

        if(dist < 30.0f) 
        {
            deathSequence.show();
        }
    }
	
	if(pos.y >= map.getHillHeight(pos.x,pos.z))
	{
		wasOnGround = true; 
		if(state != "dying")
			render->spritePtr->setTextureRect({0,0,60,60});
	}
	//let the jump mechanism reset wasOnGround.
	updateCustomMovement();
	
	gage.setValue(life);
	
}

