#include <cmath>
#include <algorithm>
#include <engine.h>
#include "player.h"
#include "map.h"
#include "assets.h"
#include "weapon.h"
#include "input.h"


void Player::init(Assets &assets)
{
	//light = makePointLight({0,0,0},{1.0f, 0.7f, 0.3f},0.2,500);
	gun = std::make_unique<Musket>();
}

void Player::getInput(Camera &camera)
{
	
	dir = {0.f, 0.f};

	if(Input::Key(ws::Key::W)) { dir.x += camera.sinYaw; dir.y += camera.cosYaw; }
	if(Input::Key(ws::Key::S)) { dir.x -= camera.sinYaw; dir.y -= camera.cosYaw; }
	if(Input::Key(ws::Key::A)) { dir.x -= camera.cosYaw; dir.y += camera.sinYaw; }
	if(Input::Key(ws::Key::D)) { dir.x += camera.cosYaw; dir.y -= camera.sinYaw; }
	
	gun->getInput();
}

void Player::look(Camera &camera, ws::Window &window)
{
    static bool captured = false;

    if(!window.hasFocus())   // release the mouse on alt-tab
    {
        if(captured) ShowCursor(TRUE);
        captured = false;
        return;
    }

    POINT center = { GetSystemMetrics(SM_CXSCREEN) / 2,
                     GetSystemMetrics(SM_CYSCREEN) / 2 };

    if(captured)
    {
        POINT p;
        if(GetCursorPos(&p))
        {
            constexpr float sensitivity = 0.003f;   // tune to taste
            camera.yaw  += (p.x - center.x) * sensitivity;
            camera.pitch = std::clamp(camera.pitch + (p.y - center.y) * sensitivity,
                                      -1.2f, 1.2f);
        }
    }
    else
    {
        ShowCursor(FALSE);
        captured = true;
    }

    if(window.hasFocus())
		SetCursorPos(center.x, center.y);
}

void Player::update(Camera &camera,ws::Window &window,Map &map)	
{
	camera.getTrigs();
	float floor = map.getHillHeight(camera.x,camera.z) - 80;
	
	//incrementally reach that position for smooth movement.
	camera.y += (floor - camera.y) * 0.2;
	
	constexpr float constSpeed = 2.f;

	// normalize so diagonal isn't faster
	float len = std::sqrt(dir.x*dir.x + dir.y*dir.y);
	if(len > 0.f)
	{
		velocity.x = dir.x / len * constSpeed;
		velocity.z = dir.y / len * constSpeed;
	}
	else
	{
		velocity.x = 0.f;
		velocity.z = 0.f;
	}

	camera.x += velocity.x;
	camera.y += velocity.y;
	camera.z += velocity.z;	
	

	if(light)
		light->position = {camera.x,camera.y + 100,camera.z};
	
	ws::Vec3f position = {camera.x,camera.y,camera.z};
	map.stayOnMap(position);
	camera.x = position.x;
	camera.y = position.y;
	camera.z = position.z;
	
	
	gun->updateGun(camera);
}


void Player::draw(ws::Window &window)
{
	gun->drawGun(window);
}