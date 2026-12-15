#include "engine.h"
#include <memory>//for unique_ptr
#include <algorithm>

void Renderer::draw(ws::Window &window)
{
	camera.getTrigs();
	float sinYaw = camera.sinYaw;
	float cosYaw = camera.cosYaw;
	float sinPitch = camera.sinPitch;
	float cosPitch = camera.cosPitch;			
	
	//see a little less so that the map has a chance to set the lighting on the possible new visible ground.
	sorted = grid.getNearby(camera.x,camera.z,camera.visible);
	const float maxDistSq = camera.visible * camera.visible;
	
    for(auto& r : sorted)
	{
		grid.updateRender(r);
        float wx = (float)r->x - (float)camera.x;
        float wy = (float)r->y - (float)camera.y;
        float wz = (float)r->z - (float)camera.z;

		// getNearby returns whole cells in a square, so trim to a circle
		if(wx*wx + wz*wz > maxDistSq) { r->depth = -1.0f; continue; }
		
        float yawZ   = wx * sinYaw   + wz * cosYaw;
        float pitchZ = wy * sinPitch + yawZ * cosPitch;
        r->depth = (pitchZ > 0.0f) ? pitchZ : -1.0f;
	}
	
	//painters algorithm. Sort near to far.
	std::sort(sorted.begin(), sorted.end(),[](const Render* a, const Render* b) {
		if(!a || !b)
			return false;
		return a->depth > b->depth;
	});
	
	ws::Drawable *d = nullptr;
	float screenX=0,screenY=0,scale = 0;
	for(Render* r : sorted)
	{
		if(!r) continue;
		if(r->depth < 0.0f) continue;
		if(!camera.project(r->x,r->y,r->z,screenX,screenY,scale))
			continue;
		
		if(r->spritePtr) 
		{
			r->spritePtr->setPosition(screenX,screenY);
			r->spritePtr->setScale(scale,scale);
			r->spritePtr->drawBlend(window.backBuffer);
		}
		if(r->roundPtr)
		{
			r->roundPtr->setPosition(screenX,screenY);
			r->roundPtr->setScale(scale,scale);
			r->roundPtr->drawTo(window);
		}
	}
	
}
Render* Renderer::createRender(std::string type,float x,float y,float z)
{
	if(type == "sprite")
		sprites.push_back(std::make_unique<ws::Sprite>());
	if(type == "round")
		rounds.push_back(std::make_unique<ws::Round>());
	
	renders.push_back(std::make_unique<Render>());
	Render* r = renders.back().get();
	
	if(type == "sprite")
		r->spritePtr = sprites.back().get();
	if(type == "round")
		r->roundPtr = rounds.back().get();
	r->x = x;
	r->y = y;
	r->z = z;
	grid.addRender(r);
	return r;
}

void Renderer::reserveExtra(std::string type,int extra)
{
	if(type == "sprite")
		sprites.reserve(sprites.size() + extra);
	if(type == "round")
		rounds.reserve(rounds.size() + extra);
}