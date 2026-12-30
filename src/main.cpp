#define WINSIMPLE_IMPL
#define WINSIMPLE_ANIMATION_IMPL

#include "audio.h"

#include "engine/engine.h"
#include <winsimple-animation.hpp>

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
	std::cout << "Building World...";
	POP::buildWorld("ASSETS/worlds/world1.script",world);



	ws::Texture skyTex;
	ws::Sprite skySpr;


	makeSky(skyTex,RES_WIDTH,RES_HEIGHT);
	skySpr.setTexture(skyTex);

	Player player;
	player.init(assets);


	ws::Text text;
	ws::Font font;
	font.loadFromSystem("Georgia");
	text.setFont(font);
	text.setFillColor(ws::Hue::black);
	text.setBorderWidth(3);
	text.setBorderColor(ws::Hue::white);
	text.setCharacterSize(25);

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

	ws::Timer timer;
	float tpf = 1.f/60.f;
	float time = 0;
	while(window.isOpen())
	{
		input.update(window);

		map.update(r3d);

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
		if(Input::Key(ws::Key::F1,true))
			displayFPS = !displayFPS;

		if(time > 0.25f) time = 0.25f; // don't spiral after a long stall
		while(time > tpf)
		{
			time -= tpf;
			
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
		
		if(!deathSequence.isFrozen())
			player.look(r3d.camera,window);

		static bool startQuit = false;
		if(ws::Global::getButton(ws::Key::Escape))
		{
			startQuit = true;
			int dead = 0;
			int maximum = 0;
			for(auto& a : actors)
			{
				if(!dynamic_cast<Mello*>(a.get()))
					continue;
				maximum++;
				if(!a->alive)
					dead++;
			}
			if(dead > 0)
				text.setString("How could you be so cruel! \nYou just decreased the stupid mello population by " + std::to_string(dead) + " out of " + std::to_string(maximum) + "!");
			else
				text.setString("Thanks for playing! \nTry shooting some mellos next time though okay! ;)");

			text.setString(text.getString() + "\nClick Left to Quit...");
			text.setOrigin(text.getBounds().width/2,text.getBounds().height/2);
			text.setPosition(window.getView().getSize().x / 2,window.getView().getSize().y / 2);
		}

		window.clear();
		window.draw(skySpr);
		r3d.draw(window);
		player.draw(window);
		if(startQuit)
		{
			window.draw(text);

			if(ws::Global::getButton(ws::Mouse::Left))
				window.close();
		}
		deathSequence.draw(window);

		if(displayFPS) window.draw(fpsText);
		window.display();
	}
	AudioShutdown();
	return 0;
}