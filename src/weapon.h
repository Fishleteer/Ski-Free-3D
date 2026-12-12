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
	virtual void updateGun(Camera &camera);                
    virtual void drawGun(ws::Window &window);
	
protected:
    virtual void onShoot(Camera &camera) {} 	
};

class Musket : public Gun
{
public:
    explicit Musket();
	
protected:
	void onShoot(Camera &camera) override;
};


