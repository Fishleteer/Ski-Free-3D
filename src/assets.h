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
	
	struct Cane
	{
		ws::Texture texture;
		ws::ShiftData
		standing,
		walking,
		running,
		dying,
		eating
		;
		Cane();
	};
	
	ws::Texture lamp;
	ws::Texture explo;
	ws::Texture mintKiller;
	ws::Texture gage;
	
	ws::Texture mainMenuBack;
	ws::Texture mainMenuButtons;
	
	
	ws::Font candyFont;
	
	void init();
};

