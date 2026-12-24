#ifndef RENDERER_H
#define RENDERER_H

#include "winsimple.hpp"
#include <memory>//for unique_ptr
#include <optional>

#include "camera.h"
#include "grid.h"

struct Render
{
	float x,y,z;
	float depth = 0;
	ws::Sprite *spritePtr = nullptr;
	ws::Round *roundPtr = nullptr;
	
	std::optional<long long> cell;//grid membership
	ws::Hue baseColor = ws::Hue::white;
	
	std::function<void(Render&, ws::Window&, float sx, float sy, float scale)> customDraw = nullptr;
	void drawDefault(ws::Window &window, float sx, float sy, float scale);
};


class Renderer
{	
	public:
	Camera camera;
	
	std::vector<std::unique_ptr<ws::Sprite>> sprites;
	std::vector<std::unique_ptr<ws::Round>> rounds;
	
	std::vector<std::unique_ptr<Render>> renders;
	std::vector<Render*> sorted;
	
	Grid grid;
	
	void draw(ws::Window &window);
	Render* createRender(std::string type,float x,float y,float z);
	void removeRender(Render *r);
	void reserveExtra(std::string type,int extra);
};

#endif