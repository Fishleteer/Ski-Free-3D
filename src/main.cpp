#define WINSIMPLE_IMPL
#define WINSIMPLE_ANIMATION_IMPL
#define WINSIMPLE_AUDIO_IMPL


#include "engine/engine.h"
#include <winsimple-audio.hpp>
#include <winsimple-animation.hpp>

#include "map.h"
#include "player.h"
#include "assets.h"
#include "creatures.h"
#include "input.h"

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
	
	
	ws::Wav music;
	music.open("ASSETS//song1.mid",-50,false);
	music.play();
	
	Assets assets;
	assets.init();
	
	Map map;
	std::cout << "Building Terrain...";
	
	Renderer r3d;
	map.makeTerrain("ASSETS//heightmap.png",r3d);
	r3d.camera = Camera(map.width/2,0,map.depth/2);
	r3d.camera.visible = 900;
	r3d.camera.perspective = 600;

	ws::Texture skyTex;
	ws::Sprite skySpr;
	
	lightColor = lightColors[3];
	
	makeSky(skyTex,RES_WIDTH,RES_HEIGHT);
	skySpr.setTexture(skyTex);
	
	Player player;
	player.init(assets);

	//Temporarily put world objects here. Later actually put them in a class meant for map construction.
	
	std::vector<std::unique_ptr<Mello>> mellos;
	std::vector<std::unique_ptr<MintKiller>> mints;
	
	std::vector<Render*> decors;
	
	for(int a=0;a < 1000;a++)
	{
		int x = std::rand()%map.width;
		int z = std::rand()%map.depth;
		Render* r = r3d.createRender("sprite",x,map.getHillHeight(x,z),z);
		
		//makePointLight({x,map.getHillHeight(x,z) + 50,z},{1.0f,0.5f,0.2f},0.5,200);
		r->spritePtr->setTexture(assets.explo);
		
		int choice = std::rand()%6;
		ws::IntRect rect = {0,0,0,0};
		switch(choice)
		{
			case 0:
				rect = {0,74,93,45};break;
			case 1:
				rect = {240,74,128,51};break;
			case 2:
				rect = {116,761,98,115};break;
			case 3:
				rect = {368,995,56,121};break;//lolly 1 
			case 4:
				rect = {0,1486,124,126};break;//lolly 3
			case 5:
				rect = {88,1613,110,127};break;//lolly 2
			default:
				rect = {368,995,56,121};break;
		}
		r->spritePtr->setTextureRect(rect);
		r->spritePtr->setOrigin(r->spritePtr->getTextureRect().width/2,r->spritePtr->getTextureRect().height - 10);
		decors.push_back(r);
	}
	
	for(int a=0;a < 500;a++)
	{
		int x = std::rand()%map.width;
		int z = std::rand()%map.depth;
		auto mello = std::make_unique<Mello>();
		mello->init({x,map.getHillHeight(x,z),z},assets,r3d);
		actors.push_back(mello.get());
		mellos.push_back(std::move(mello));
	}
	
	for(int a=0;a < 20;a++)
	{
		int x = std::rand()%map.width;
		int z = std::rand()%map.depth;
		auto mint = std::make_unique<MintKiller>();
		mint->init({x,map.getHillHeight(x,z),z},assets,r3d);
		actors.push_back(mint.get());
		mints.push_back(std::move(mint));
	}
	
	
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
			player.getInput(r3d.camera);
			player.update(r3d.camera,window,map);
			for(auto& m : mellos)
				m->update(map,r3d.camera,assets);
			//for(auto& m : mints)
			//	m->update(map,r3d.camera,assets);
			
			Input::endTick();
		}
		player.look(r3d.camera,window);
		
		static bool startQuit = false;
		if(ws::Global::getButton(ws::Key::Escape))
		{
			startQuit = true;
			int dead = 0;
			int maximum = mellos.size();
			for(auto& m : mellos)
			{
				if(!m->alive)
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
		
		if(displayFPS) window.draw(fpsText);
		window.display();
	}
	return 0;
}