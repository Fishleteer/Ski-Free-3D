#include "death.h"
#include "camera.h"
#include "map.h"
#include <algorithm>
#include <cmath>
#include <string>
#include "audio.h"

DeathSequence deathSequence;

void DeathSequence::show()
{
    // Stop all sounds.
    for(int a=0;a<16;a++)
		StopChannel(a);

    PlayAudio("ASSETS//died.wav",FindFreeChannel());
    

    static ws::Texture tex;
    tex.create(960, 540, ws::Hue(140, 0, 0, static_cast<int>(255 / 2)));
    sprite.setTexture(tex,true);
	
	
    static ws::Font font;
    font.loadFromFile("ASSETS//hHajiro.ttf");
    text.setFont(font);
    text.setFillColor(ws::Hue::red);
    text.setCharacterSize(50);
    text.setString("YOU DIED!");
    text.setOrigin(text.getBounds().width / 2, text.getBounds().height / 2);
    text.setPosition(960 / 2, 540 / 2);
    frozen = true;
}

void DeathSequence::draw(ws::Window &window)
{	
    if(!frozen) return;
    sprite.drawBlend(window.backBuffer);
    window.draw(text);
}