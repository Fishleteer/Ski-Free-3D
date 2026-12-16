#pragma once
#ifndef MAP_H
#define MAP_H

#include "engine/engine.h"
#include <cstdint>
#include <string>

class Map
{
	public:
	
	
	static constexpr int STEP = 4;
	std::vector<std::uint8_t> heights;
	int cols = 0, rows = 0;
	bool loadHeights(const std::string &path);	

	//world coordinates. Never change even if the image is a different size. Image just adds contents to it.
	int width = 10012;
	int depth = 10012;
	int density = 55;//40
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
	
	
	std::vector<Render*> decors;
};

#endif