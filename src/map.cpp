#include "engine/engine.h"
#include "map.h"
#include <algorithm>
#include "GUI.h"

bool Map::loadHeights(const std::string &path)
{
	ws::Texture image;
	if(!image.loadFromFile(path)) return false;

	cols = image.getSize().x;
	rows = image.getSize().y;
	if(cols <= 0 || rows <= 0) return false;

	heights.resize((size_t)cols * rows);
	for(int z = 0; z < rows; z++)
		for(int x = 0; x < cols; x++)
			heights[(size_t)z * cols + x] = image.getPixel(x, z).r;
	return true;
}

float Map::getHillHeight(float x, float z)
{
	if(heights.empty() || !(x >= 0 && x < width && z >= 0 && z < depth))
		return 0;

	//the map is a grid of posts. So find the number between those posts like (2.5 is between posts 2 and 3).
	// convert world units to map grid units. 
	float fx = x * cols / width;
	float fz = z * rows / depth;
	
	//use int conversion to chop off the decimal and find the grid post.
	int x0 = std::min((int)fx, cols - 1), z0 = std::min((int)fz, rows - 1);
	//now the next posts over are exactly +1 over.
	int x1 = std::min(x0 + 1, cols - 1),  z1 = std::min(z0 + 1, rows - 1);
	
	//these are the chopped off decimals. They say how far it is from post A to B.
	float tx = fx - x0, tz = fz - z0;//eg: fx = 2.5 - 2

	//2d to 1d access.
	auto at = [&](int i, int j){ 
		return (float)heights[(size_t)j * cols + i]; 
	};
	
	//Blend the four posts heights. Bilinear Interpolation.
	//start at one value and travel a fraction t of the way to the other.
	//formula: start + (end - start) * t
	
	//(along the top edge)
	float a = at(x0, z0) + (at(x1, z0) - at(x0, z0)) * tx;
	//(along the bottom edge)
	float b = at(x0, z1) + (at(x1, z1) - at(x0, z1)) * tx;
	
	//(between a and b)
	return (a + (b - a) * tz) * yDensity;
}

void Map::makeTerrain(std::string path,Renderer &renderer) 
{
	if(!loadHeights(path)) return;
	
	renderer.reserveExtra("round",(width/density + 1)*(depth/density + 1));
	
	for(float x = 0; x < width; x += density) 
	{
		for(float z = 0; z < depth; z += density) 
		{	
			float y = getHillHeight(x, z);
			ground.push_back(renderer.createRender("round",x,y,z));
			
			
			
			ws::Hue color = ws::Hue::white;
			
			ws::Round &r = *ground.back()->roundPtr;
			r.setBorderWidth(0);
			r.setSize(TERRAIN_RADIUS*2,TERRAIN_RADIUS*2);
			r.setOrigin(TERRAIN_RADIUS,0); 
			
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
	auto nearby = renderer.grid.getNearby(renderer.camera.x,renderer.camera.z,renderer.camera.visible + 100);
	for(int a=0;a < nearby.size();a++)
		makeLighting(nearby[a],renderer.camera.visible);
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
	if(gameState != GameState::GAMEPLAY) return;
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
