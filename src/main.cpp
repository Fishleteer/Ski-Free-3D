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

#include <filesystem>

#define RES_WIDTH 960
#define RES_HEIGHT 540


int main()
{
	//establish exe working directory so that running from cmd wont mess it up.
    wchar_t buf[MAX_PATH];
    DWORD n = GetModuleFileNameW(nullptr, buf, MAX_PATH);
    if(n > 0 && n < MAX_PATH)
        std::filesystem::current_path(std::filesystem::path(buf).parent_path());
	
	Assets assets;
	assets.init();
	
	Map map;
	std::cout << "Building Terrain...";
	
	Renderer r3d;
	map.makeTerrain("ASSETS//heightmap.png",r3d);
	r3d.camera.visible = 500;
	r3d.camera = Camera(map.width/2,0,map.depth/2);

	ws::Texture skyTex;
	ws::Sprite skySpr;
	makeSky(skyTex,RES_WIDTH,RES_HEIGHT);
	skySpr.setTexture(skyTex);
	
	Player player;
	player.init(assets);

	//Temporarily put world objects here. Later actually put them in a class meant for map construction.
	Mello mello;
	mello.init({r3d.camera.x,r3d.camera.y,r3d.camera.z},assets,r3d);
	//

	ws::Window window(RES_WIDTH,RES_HEIGHT,"");
	window.getView().setSize({RES_WIDTH,RES_HEIGHT});
	
	ws::Timer timer;
	float tpf = 1.f/60.f;
	float time = 0;
	while(window.isOpen())
	{
		map.update(r3d);
		time += timer.restart();
		while(time > tpf)
		{
			time -= tpf;
			player.update(r3d.camera,window,map);
			mello.update(map,assets);
		}
		
		window.clear();
		window.draw(skySpr);
		r3d.draw(window);
		player.draw(window);
		window.display();
	}
	return 0;
}