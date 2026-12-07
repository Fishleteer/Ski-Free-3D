#pragma once
#include <engine.h>
#include "FlowManager/flow.h"

class Assets; 
class Ark;

class Gun
{
	public:
	Ark *ark = nullptr;
	ws::Texture texture;
	ws::Sprite sprite;
	Flow flow;

	private:
	std::string name = "";
	bool stable = false;
	bool hiding = false;
	bool shoot = false;
	
	bool lastLeft = false;
	bool lastRight = false;
	
	public:
	
    virtual ~Gun() = default;

	void initGun(std::string name, Assets &assets);
	void hideGun();
	void showGun();
    virtual void updateGun();                
    virtual void drawGun(ws::Window &window);
	
protected:
    virtual void onShoot() {} 	
};

class Musket : public Gun
{
public:
    explicit Musket(Assets &assets);
	
protected:
	void onShoot() override;
};


