#include "raycast.h"
#include "renderer.h"

namespace Ray
{
	static float dot(const ws::Vec3f& a,const ws::Vec3f& b)
	{
		return a.x*b.x + a.y*b.y + a.z*b.z;
	}

	bool boundingSphere(const Render& r,ws::Vec3f& center,float& radius)
	{
		const ws::Drawable* d = r.roundPtr;
		if(!d) return false;

		ws::Vec2i size = d->getSize();
		ws::Vec2i origin = d->getOrigin();

		center = ws::Vec3f(r.x, r.y + (size.y * 0.5f) - origin.y, r.z);
		radius = (size.x + size.y) * 0.25f;
		return true;
	}

	//true if the ray hits a non-transparent pixel; t is the distance to it
	static bool hitSprite(const Render& r,const ws::Vec3f& from,const ws::Vec3f& dir,float& t)
	{
		ws::Sprite* s = r.spritePtr;
		if(!s->hasTexture()) return false;

		//sprite axes, turned to face the ray
		ws::Vec3f right(dir.z, 0.0f, -dir.x);
		if(right.getDistance() < 0.0001f) right = ws::Vec3f(1,0,0); //straight up or down
		right.normalize();

		//dir x right
		ws::Vec3f down(
			dir.y*right.z - dir.z*right.y,
			dir.z*right.x - dir.x*right.z,
			dir.x*right.y - dir.y*right.x);

		ws::Vec3f anchor(r.x,r.y,r.z);
		t = dot(anchor - from,dir);
		if(t < 0) return false;

		//where the ray crosses the sprite, in sprite pixels
		ws::Vec3f offset = from + dir*t - anchor;
		float u = dot(offset,right) + s->getOrigin().x;
		float v = dot(offset,down) + s->getOrigin().y;

		ws::IntRect rect = s->getTextureRect();
		if(u < 0 || v < 0 || u >= rect.width || v >= rect.height) return false;

		return s->getTexture().getPixel(rect.left + (int)u, rect.top + (int)v).a >= 128;
	}

	Render* castRay(Renderer &renderer,ws::Vec3f from,float range,ws::Vec3f to,Render* ignore)
	{
		//get direction
		ws::Vec3f dir = (to - from).normalized();
		if(dir.getDistance() == 0) return nullptr;

		Render* closest = nullptr;
		float closestT = range;	
		
		for(Render* n : renderer.grid.getNearby(from.x,from.z,range))
		{
			if(!n) continue;
			if(ignore && n == ignore) continue;
			
			float t = 0;
			if(n->spritePtr)
			{
				if(!hitSprite(*n,from,dir,t)) continue;
				if(t > closestT) continue;
			}
			else
			{
				ws::Vec3f center;
				float radius;
				if(!boundingSphere(*n,center,radius)) continue;
				
				//from the ray's origin to the sphere's center
				ws::Vec3f m = center - from;
				t = dot(m,dir);
				if(t < 0 || t > closestT) continue;
				if(dot(m,m) - t*t > radius*radius) continue;
			}

			closest = n;
			closestT = t;
		}
		return closest;
	}
}