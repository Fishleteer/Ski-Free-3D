#pragma once
#include <fstream>

namespace POP
{
	struct World
	{
		Assets& assets;
		Map& map;
		Renderer& r3d;	
	};
	
	inline void makeLollypops(World &w,int n)
	{
		for(int a=0;a < n;a++)
		{
			int x = std::rand()%w.map.width;
			int z = std::rand()%w.map.depth;
			Render* r = w.r3d.createRender("sprite",x,w.map.getHillHeight(x,z),z);
			
			//makePointLight({x,map.getHillHeight(x,z) + 50,z},{1.0f,0.5f,0.2f},0.5,200);
			r->spritePtr->setTexture(w.assets.explo);
			
			int choice = std::rand()%3;
			ws::IntRect rect = {0,0,0,0};
			switch(choice)
			{
				case 0:
					rect = {368,995,56,121};break;//lolly 1 
				case 1:
					rect = {0,1486,124,126};break;//lolly 3
				case 2:
					rect = {88,1613,110,127};break;//lolly 2
				default:
					rect = {88,1613,110,127};break;//lolly 2
			}
			r->spritePtr->setTextureRect(rect);
			r->spritePtr->setOrigin(r->spritePtr->getTextureRect().width/2,r->spritePtr->getTextureRect().height - 10);
			w.map.decors.push_back(r);
		}	
	}
	
	//eg:
	//spawn<Mello>(w,500);
	//spawn<MintKiller>(w,20);
	template<class T>
	inline void spawn(World& w, int n)
	{
		for(int a=0;a < n;a++)
		{
			int x = std::rand()%w.map.width;
			int z = std::rand()%w.map.depth;
			auto c = std::make_unique<T>();
			c->init({x,w.map.getHillHeight(x,z),z},w.assets,w.r3d);
			actors.push_back(std::move(c));
		}
	}
	template<class T>
	inline void spawnGroup(World& w,int number,int spacing)
	{
		int bx = std::rand()%w.map.width;
		int bz = std::rand()%w.map.depth;
		for(int a=0;a < number;a++)
		{
			
			int dx = std::rand()%(spacing * number);
			int dz = std::rand()%(spacing * number);
			
			int x = bx + ((dx+1) / 2);
			int z = bz + ((dz+1) / 2);
			
			auto c = std::make_unique<T>();
			c->init({x,w.map.getHillHeight(x,z),z},w.assets,w.r3d);
			actors.push_back(std::move(c));
		}		
	}
	
	inline bool buildWorld(std::string path,World &w)
	{
		w.map.makeTerrain("ASSETS//heightmap.png",w.r3d);
		w.r3d.camera = Camera(w.map.width/2,0,w.map.depth/2);
		w.r3d.camera.visible = 900;
		w.r3d.camera.perspective = 600;		
		
		
		auto safeStoi = [](const std::string &str) -> int {
			int res = 0;
			try {
				res = std::stoi(str);
			} catch(...) {
				return 0;
			}
			return res;
		};
		
		
		
		std::ifstream file(path);
		if(!file.is_open())
			return false;
		std::string token;
		std::string token2;
		int number = 0;
		std::streampos oldPos;
				
		while(file >> token)
		{
			if(token == "TIME")
			{
				file >> token;
				lightColor = lightColors[safeStoi(token)];
				continue;
			}
			if(token == "DECOR")
			{
				file >> token;
				file >> token2;
				int n = safeStoi(token2);
				if(token == "LOLLYPOP")
					makeLollypops(w,n);
				continue;
			}
			if(token == "ACTOR")
			{
				file >> token;
				file >> token2;
				
				std::string density;
				int d = 0;
				std::string token3 = "";
				oldPos = file.tellg();
				bool group = false;
				if(file >> token3 && token3 == "GROUP")
				{
					file >> density;
					d = safeStoi(density);
					group = true;
				}
				else
					file.seekg(oldPos);
				
				int n = safeStoi(token2);
				if(token == "MELLO")
				{
					if(!group)
						spawn<Mello>(w,n);
					else 
					{
						int extra = n;
						int amount = 0;
						while(extra > 0)
						{
							if(extra > 10)
								amount = 5 + (std::rand()%5);
							else
								amount = extra;
							
							spawnGroup<Mello>(w,amount,d);
							extra -= amount;
						}
					}
				}
				//if(token == "CANDYCANE")
				//	spawn<Cane>(w,n);
				if(token == "MINTKILLER")
					spawn<MintKiller>(w,n);
			}
			
		}
		file.close();
		
		PlayAudio("ASSETS//song1.ogg",CH_MUSIC,true,true);
		PlayAudio("ASSETS//winter.mp3",CH_ATMOSPHERE,true,true);
		
		return true;
	}
}