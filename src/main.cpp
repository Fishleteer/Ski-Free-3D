#define WINSIMPLE_IMPL
#define WINSIMPLE_ANIMATION_IMPL

#include "audio.h"

#include "engine/engine.h"
#include <winsimple-animation.hpp>

#include "GUI.h"
#include "map.h"
#include "player.h"
#include "assets.h"
#include "creatures.h"
#include "input.h"
#include "script.h"
#include "death.h"

#include <filesystem>

#define RES_WIDTH 960
#define RES_HEIGHT 540

//seed the randomness
#include <cstdlib>
#include <ctime>
#include <future>
#include <chrono>


int main()
{
	std::srand(static_cast<unsigned int>(std::time(nullptr)));



	//establish exe working directory so that running from cmd wont mess it up.
    wchar_t buf[MAX_PATH];
    DWORD n = GetModuleFileNameW(nullptr, buf, MAX_PATH);
    if(n > 0 && n < MAX_PATH)
        std::filesystem::current_path(std::filesystem::path(buf).parent_path());

	if(!AudioInit()) MessageBoxA(nullptr, "Audio init failed", "Candivores", MB_OK); 
	

	Assets assets;
	Map map;
	Renderer r3d;

	assets.init();


	POP::World world{assets,map,r3d};

	ws::Texture skyTex;
	ws::Sprite skySpr;


	Player player;
	player.init(assets);


	//Evacuation text
	ws::Text text;
	ws::Font font;
	font.loadFromSystem("Georgia");
	text.setFont(font);
	text.setFillColor(ws::Hue::black);
	text.setBorderWidth(3);
	text.setBorderColor(ws::Hue::white);
	text.setCharacterSize(25);
	
	bool startQuit = false;
	float evacTimer = 0;

	//

	ws::Window window(RES_WIDTH,RES_HEIGHT,"");
	window.getView().setSize({RES_WIDTH,RES_HEIGHT});
	window.setFullscreen(true);

	Input::Sampler input;

	//Frames Per Second Timer.
	ws::Text fpsText;
	fpsText.setFont(font);
	fpsText.setFillColor(ws::Hue::white);
	fpsText.setCharacterSize(20);
	fpsText.setPosition(10,10);

	float fpsTime = 0;
	int frames = 0;
	bool displayFPS = false;
	//
	
	std::unique_ptr<GUI> gui;
	setGUI<MainMenu>(gui,assets);
	
	ws::Timer timer;
	float tpf = 1.f/60.f;
	float time = 0;
	
	const std::string worldPath = "ASSETS/worlds/world1.script";
	std::future<bool> loading;
	
	while(window.isOpen())
	{		
		auto initGameplay = [&](){
			PlayAudio("ASSETS//song1.ogg",CH_MUSIC,true,true);
			PlayAudio("ASSETS//winter.mp3",CH_ATMOSPHERE,true,true);
			
			makeSky(skyTex,RES_WIDTH,RES_HEIGHT);
			skySpr.setTexture(skyTex);
			
			deathSequence.frozen = false;
			
			ShowCursor(FALSE);
		};

		if(gameState == GameState::STARTBUILDWORLD)
		{
			//always rebuild so that game is not the same.
			unsigned seed = std::rand();
			loading = std::async(std::launch::async, [&world, worldPath, seed]
			{
				std::srand(seed); // rand() is seeded per thread on Windows
				return POP::buildWorld(worldPath, world);
			});
			gameState = GameState::BUILDWORLD;
		}

		if(gameState == GameState::BUILDWORLD)
		{
			if(loading.wait_for(std::chrono::seconds(0)) == std::future_status::ready)
			{
				if(loading.get())
				{
					world.path = worldPath;
					initGameplay();

					gameState = GameState::GAMEPLAY;
				}
				else
					gameState = GameState::MAINMENU;
			}
			else
			{
				text.setString("Teleporting to Candyland");
				text.setOrigin(text.getBounds().width/2,text.getBounds().height/2);
				text.setPosition(RES_WIDTH/2,RES_HEIGHT/2);
			}
			
		}

		input.update(window);
		
		float dt = timer.restart();
		time += dt;

		fpsTime += dt;
		frames++;
		if(fpsTime >= 0.5f)   // refresh twice a second so it's readable
		{
			fpsText.setString("FPS: " + std::to_string((int)(frames / fpsTime + 0.5f)));
			fpsTime = 0;
			frames = 0;
		}
		
		if(gameState != GameState::BUILDWORLD)
			map.update(r3d);

		if(time > 0.25f) time = 0.25f; // don't spiral after a long stall
		while(time > tpf)
		{
			time -= tpf;

			if(Input::Key(ws::Key::F1,true))
				displayFPS = !displayFPS;
			
			if(gui && gameState != GameState::GAMEPLAY) gui->update();
			
			if(gameState != GameState::GAMEPLAY)
			{
				Input::endTick();
				continue;
			}
			
			if(Input::Key(ws::Key::Escape,true))
			{
				if(deathSequence.isFrozen())
				{
					setGUI<MainMenu>(gui,assets);
					gameState = GameState::MAINMENU;
				}
				else
				{
					startQuit = !startQuit;
					evacTimer = startQuit ? 9.f : 0.f;
				}
			}					
			
			if(!deathSequence.isFrozen())
			{
				player.getInput(r3d.camera);
				player.update(r3d,window,map);
				
				for(auto& c : actors)
				{
					
					c->updateReply();
					
					float dx = c->pos.x - r3d.camera.x;
					float dz = c->pos.z - r3d.camera.z;
					float dist = std::sqrt(dx*dx + dz*dz);
					if(dist > r3d.camera.visible + 100) continue;

					c->update(map,r3d,assets);
				}
			}
			Input::endTick();
		}
		
		AudioUpdate(); 
		
		if(gameState == GameState::GAMEPLAY && !deathSequence.isFrozen())
			player.look(r3d.camera,window);

		if(startQuit)
		{
			
			evacTimer -= dt;
			text.setString("Evacuating to safehouse..." + std::to_string(static_cast<int>(evacTimer)));
			text.setOrigin(text.getBounds().width/2, text.getBounds().height/2);
			text.setPosition(RES_WIDTH/2, RES_HEIGHT/2);			

			if(evacTimer <= 0)
			{
				startQuit = false;
				gameState = GameState::MAINMENU;
				setGUI<MainMenu>(gui,assets);
			}
		}

		window.clear();
		window.draw(skySpr);
		
		if(gameState == GameState::GAMEPLAY)
		{
			r3d.draw(window);
			player.draw(window);
			if(startQuit)
				window.draw(text);
			deathSequence.draw(window);
		}
		else
		{
			if(gui)
				gui->draw(window);
			if(gameState == GameState::BUILDWORLD)
				window.draw(text);
		}
		if(displayFPS) window.draw(fpsText);
		window.display();
		
		if(gameState == GameState::QUIT)
			window.close();
	}
	AudioShutdown();
	return 0;
}