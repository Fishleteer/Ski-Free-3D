#pragma once
#include "engine/engine.h"
#include <winsimple-animation.hpp>


class Assets
{
	public:
	
	struct Mello
	{
		ws::Texture texture;
		
		ws::ShiftData 
		standing,
		walking,
		running,
		dying
		;
		
		Mello();
	}mello;
	
	ws::Texture lamp;
	ws::Texture explo;
	
	void init();
};

