#pragma once
#include <engine.h>
#include "FlowManager/pixrun.h"
#include "FlowManager/flow.h"

class Gun
{
	public:
	ws::Texture texture;
	ws::Sprite sprite;
	Flow flow;
	
	struct Smoke
	{
		Render* render;
		Flow flow;
	};
	std::vector<Smoke> smokes;
	
	std::string name = "";
	bool stable = false;
	bool hiding = false;
	bool shoot = false;
	int aimX = 0;
	int aimY = 0;
	
	
    virtual ~Gun() = default;


	void initGun(std::string name);
	void hideGun();
	void showGun();
    void getInput();
	void updateSmokes(Renderer &renderer);
	void createSmoke(Renderer &renderer,ws::Vec3f pos);
	virtual void updateGun(Renderer &renderer);                
    virtual void drawGun(ws::Window &window);
	
protected:
    virtual void onShoot(Renderer &renderer) {} 	
};

class Musket : public Gun
{
public:
    explicit Musket();
	float damage = 100/3;
protected:
	void onShoot(Renderer &renderer) override;
};


