#include "winsimple.hpp"
#include "GUI.h"
#include "assets.h"
#include "audio.h"

GameState gameState;

void MainMenu::init(Assets &assets)
{
	PlayAudio("ASSETS//menu.mp3",CH_MUSIC,true,true);
	PlayAudio("ASSETS//nature.mp3",CH_ATMOSPHERE,true,true);
			
	sprite[0].setTexture(assets.mainMenuBack);
	sprite[1].setTexture(assets.mainMenuButtons);
	text.setFont(assets.candyFont);
	text.setFillColor(ws::Hue::black);
	text.setBorderWidth(0);
	text.setBorderColor(ws::Hue::transparent);
	text.setCharacterSize(20);
	
	ShowCursor(TRUE);
}

void MainMenu::update()
{
	
}

void MainMenu::draw(ws::Window &window)
{
	sprite[0].drawBlend(window.backBuffer);
	sprite[1].drawBlend(window.backBuffer);
	
	ws::Vec2f MPosition = window.toWorld(ws::Global::getMousePos(window));
	
	for(int a=0; a < 4; a++)
	{
		text.setCharacterSize(30);
		std::string str = "Hunt";
		if(a == 1) str = "Options";
		if(a == 2) str = "Trophy";
		if(a == 3) str = "Quit";
		
		text.setString(str);
		text.setOrigin(text.getBounds().width/2,text.getBounds().height/2);
		text.setPosition(210,205 + (70 * a));
		
		static int lastContained = -1;
		if(text.contains(MPosition))
		{
			if(lastContained != a)
			{
				PlayVoice("ASSETS//buttonThump.wav");
				lastContained = a;
			}
			text.setCharacterSize(35);
			text.setOrigin(text.getBounds().width/2,text.getBounds().height/2);
		
			if(ws::Global::getButton(ws::Mouse::Left))
			{
				if(str == "Hunt" && gameState != GameState::BUILDWORLD)
					gameState = GameState::STARTBUILDWORLD;
				if(str == "Quit")
					gameState = GameState::QUIT;
				
			}
		
		}
		else
		{
			if(lastContained == a)
				lastContained = -1;
		}
		window.draw(text);
	}
}