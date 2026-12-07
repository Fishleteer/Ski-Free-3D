#include "engine/engine.h"
#include "map.h"
#include <algorithm>

float Map::getHillHeight(float x, float z) 
{
	if(x >= 0 && x < image.getSize().x && z >= 0 && z < image.getSize().y)
		return (float)image.getPixel(x,z).r * yDensity;
	return 0;
}

void Map::makeTerrain(std::string path,Renderer &renderer) 
{
	if(!image.loadFromFile(path))
		return;
	width = image.getSize().x;
	depth = image.getSize().y;
	
	if(width == 0 || depth == 0)
		return;
	
	renderer.reserveExtra("round",(width/density)*(depth/density));
	
	for(float x = 0; x < image.getSize().x; x += density) 
	{
		for(float z = 0; z < image.getSize().y; z += density) 
		{	
			float y = getHillHeight(x, z);
			ground.push_back(renderer.createRender("round",x,y,z));
			
			
			
			ws::Hue color = ws::Hue::white;
			
			int rand = std::rand()%1001;
			if(rand == 1000)
				color = ws::Hue(0,0,255,70);
			else if(rand == 0)
				color = ws::Hue(0,255,0,70);
				
			
			if(rand == 1000 || rand == 0)
			{
				//semitransparent
				ws::Round &r = *ground.back()->roundPtr;
				r.setBorderWidth(5);
				r.setSize(TERRAIN_RADIUS*2,TERRAIN_RADIUS*2);
				r.setOrigin(TERRAIN_RADIUS,0);
				
				makePointLight({ground.back()->x,ground.back()->y + 8.0f,ground.back()->z},{color.r /255.f,color.g/255.f,color.b/255.f},3.0,300);
			}
			else
			{
				ws::Round &r = *ground.back()->roundPtr;
				r.setBorderWidth(0);
				r.setSize(TERRAIN_RADIUS*2,TERRAIN_RADIUS*2);
				r.setOrigin(TERRAIN_RADIUS,0); 
				
			}
			ground.back()->roundPtr->setFillColor(color);
			ground.back()->roundPtr->setBorderColor(ws::Hue(color.r,color.g,color.b,120));
			
			ground.back()->baseColor = color;
		}
	}
	
}

void Map::makeLighting(Render* d,float visibleDistance)
{
	if(!d || !d->roundPtr)
		return;
	ws::Vec3f normal = getTerrainNormal(d->x, d->z);
	ws::Hue foggedColor = getLighting(d->baseColor,normal,{d->x,d->y,d->z},d->depth,visibleDistance);

	d->roundPtr->setFillColor(foggedColor);
	d->roundPtr->setBorderColor(foggedColor);				
}

void Map::makeLighting(Renderer &renderer)
{
	auto nearby = renderer.grid.getNearby(renderer.camera.x,renderer.camera.z,renderer.camera.visible);
	for(int a=0;a < nearby.size();a++)
	{
		makeLighting(nearby[a],renderer.camera.visible);
	}
} 

ws::Vec3f Map::getTerrainNormal(float x, float z) 
{
	const float eps = density*4;
	
	float hL = getHillHeight(x - eps, z);
	float hR = getHillHeight(x + eps, z);
	float hD = getHillHeight(x, z - eps);
	float hU = getHillHeight(x, z + eps);

	float gradX = (hR - hL) / (2.0f * eps);
	float gradZ = (hU - hD) / (2.0f * eps);

	ws::Vec3f normal = { -gradX, 1.0f, -gradZ };
	return normal.normalized();
}

void Map::update(Renderer &renderer)
{
	makeLighting(renderer);
}

void Map::stayOnMap(ws::Vec3f &pos)
{
	//guard against NaN
	if(!std::isfinite(pos.x) || !std::isfinite(pos.z))
    {
        pos.x = float(width)  * 0.5f;
        pos.z = float(depth) * 0.5f;
    }
	
    // pos.x/pos.z are in the same units as the heightmap pixels
    // (getHillHeight uses them directly as pixel indices), so clamp to [0, width].
    const float margin = TERRAIN_RADIUS;
    const float maxX   = float(width)  - margin;
    const float maxZ   = float(depth)  - margin;

    pos.x = std::clamp(pos.x, margin, maxX);
    pos.z = std::clamp(pos.z, margin, maxZ);	
}
