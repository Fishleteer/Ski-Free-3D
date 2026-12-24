#include "engine.h"
#include <memory>//for unique_ptr
#include <algorithm>

void Render::drawDefault(ws::Window &window,float sx,float sy,float scale)
{
	if(spritePtr)
	{
		spritePtr->setPosition(sx, sy);
		spritePtr->setScale(scale, scale);
		spritePtr->drawBlend(window.backBuffer);
	}
	if(roundPtr)
	{
		roundPtr->setPosition(sx, sy);
		roundPtr->setScale(scale, scale);
		roundPtr->drawTo(window);
	}
}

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
		
		if(r->customDraw)
			r->customDraw(*r,window,screenX,screenY,scale);
		else
			r->drawDefault(window,screenX,screenY,scale);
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

void Renderer::removeRender(Render *r)
{
	if(!r) return;

	auto it = std::find_if(renders.begin(),renders.end(),[r](const std::unique_ptr<Render>& p) { 
		return p.get() == r; 
	});
	if(it == renders.end()) return;	
	
	grid.removeRender(r);
	sorted.erase(std::remove(sorted.begin(), sorted.end(), r), sorted.end());
	
	if(r->spritePtr)
	{
		ws::Sprite* s = r->spritePtr;
		sprites.erase(std::remove_if(sprites.begin(), sprites.end(),
			[s](const std::unique_ptr<ws::Sprite>& p) { 
				return p.get() == s; 
			}),
			sprites.end());
	}
	if(r->roundPtr)
	{
		ws::Round* c = r->roundPtr;
		rounds.erase(std::remove_if(rounds.begin(), rounds.end(),
			[c](const std::unique_ptr<ws::Round>& p) { 
				return p.get() == c; 
			}),
			rounds.end());
	}

	renders.erase(it);
}

void Renderer::reserveExtra(std::string type,int extra)
{
	if(type == "sprite")
		sprites.reserve(sprites.size() + extra);
	if(type == "round")
		rounds.reserve(rounds.size() + extra);
}