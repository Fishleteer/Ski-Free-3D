#pragma once
#ifndef MAP_H
#define MAP_H

#include "engine/engine.h"


class Map
{
	public:
	
	ws::Texture image;
	int width = 8192;
	int depth = 8192;
	int density = 40;
	int yDensity = 5;

	float TERRAIN_RADIUS = 50;	
	std::vector<Render*> ground;
	
	float visibleDistance = 500;
	
	float getHillHeight(float x, float z);
	void makeTerrain(std::string path,Renderer &renderer);
	void makeLighting(Render* d,float visibleDistance);
	void makeLighting(Renderer &renderer);
	ws::Vec3f getTerrainNormal(float x, float z);
	void update(Renderer &renderer);
	void stayOnMap(ws::Vec3f &pos);
};

#endif