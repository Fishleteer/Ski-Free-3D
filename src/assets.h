#pragma once
#include "engine/engine.h"
#include <winsimple-animation.hpp>
#include "FlowManager/flow.h"


class Assets
{
	public:
	
	Ark ark;
	
	struct Mello
	{
		ws::Texture texture;
		
		ws::ShiftData 
		standing,
		walking,
		running
		;
		
		Mello();
	}mello;
	
	
	void init();
};

