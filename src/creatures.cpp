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
std::vector<Actor> actors;

void Behavior::initBehavior(ws::Vec3f position)
{
	pos = position;		
}
void Behavior::updateBehavior(Map &map)
{
	map.stayOnMap(pos);
	pos.y = map.getHillHeight(pos.x,pos.z);
}

void Mello::init(ws::Vec3f position,Assets &assets,Renderer &renderer)
{
	render = renderer.createRender("sprite",position.x,position.y,position.z);
	if(!render || !render->spritePtr) return;
	ws::Sprite &spr = *render->spritePtr;
	
	spr.setTexture(assets.mello.texture);
	shift = assets.mello.standing;
	spr.setTextureRect(ws::Shift(shift));
	spr.setOrigin(spr.getTextureRect().width/2,spr.getTextureRect().height);
	
	initBehavior(position);
}

void Mello::update(Map &map,Assets &assets)
{
	if(!render) return;
	updateBehavior(map);

	render->x = pos.x;
	render->y = pos.y;
	render->z = pos.z;
	
}



