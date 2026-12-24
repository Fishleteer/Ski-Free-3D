#pragma once
#include "engine/engine.h"

struct DeathSequence
{
	bool frozen = false;
	ws::Sprite sprite;
	ws::Text text;
	
	void show();
	void draw(ws::Window &window);

    bool isFrozen() const { return frozen; }
};

extern DeathSequence deathSequence;