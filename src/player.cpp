#include <cmath>
#include <algorithm>
#include <engine.h>
#include "player.h"
#include "map.h"
#include "assets.h"
#include "input.h"
#include "audio.h"
#include "GUI.h"

void Player::init(Assets &assets)
{
	//light = makePointLight({0,0,0},{1.0f, 0.7f, 0.3f},0.2,500);
}

void Player::getInput(Camera &camera)
{
	if(gameState != GameState::GAMEPLAY) return;
	dir = {0.f, 0.f};

	if(Input::Key(ws::Key::W)) { dir.x += camera.sinYaw; dir.y += camera.cosYaw; }
	if(Input::Key(ws::Key::S)) { dir.x -= camera.sinYaw; dir.y -= camera.cosYaw; }
	if(Input::Key(ws::Key::A)) { dir.x -= camera.cosYaw; dir.y += camera.sinYaw; }
	if(Input::Key(ws::Key::D)) { dir.x += camera.cosYaw; dir.y -= camera.sinYaw; }
	static bool wasHiding = false;
	if(Input::Key(ws::Key::Shift)) 
	{
		speed = runSpeed;
		if(!tools.gun->hiding && !wasHiding)
		{
			tools.gun->hideGun();
			wasHiding = true;
		}
	}
	else 
	{
		speed = walkSpeed;
		if(wasHiding)
			tools.gun->showGun();
		wasHiding = false;
	}
	
	if(Input::Key(ws::Key::C,true))
		tools.callCreature("ASSETS//roar1.wav",{camera.x, camera.y, camera.z});
	
}

void Player::look(Camera &camera, ws::Window &window)
{
	if(gameState != GameState::GAMEPLAY) return;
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

void Player::update(Renderer &r3d,ws::Window &window,Map &map)	
{	
	if(gameState != GameState::GAMEPLAY) return;
	
	r3d.camera.getTrigs();
	float floor = map.getHillHeight(r3d.camera.x,r3d.camera.z) - 80;
	
	//incrementally reach that position for smooth movement.
	r3d.camera.y += (floor - r3d.camera.y) * 0.2;
	
	// normalize so diagonal isn't faster
	float len = std::sqrt(dir.x*dir.x + dir.y*dir.y);
	if(len > 0.f)
	{
		velocity.x = dir.x / len * speed;
		velocity.z = dir.y / len * speed;
	}
	else
	{
		velocity.x = 0.f;
		velocity.z = 0.f;
	}

	r3d.camera.x += velocity.x;
	r3d.camera.y += velocity.y;
	r3d.camera.z += velocity.z;	
	

	if(light)
		light->position = {r3d.camera.x,r3d.camera.y + 100,r3d.camera.z};
	
	ws::Vec3f position = {r3d.camera.x,r3d.camera.y,r3d.camera.z};
	map.stayOnMap(position);
	r3d.camera.x = position.x;
	r3d.camera.y = position.y;
	r3d.camera.z = position.z;
	
	AudioSetListener(r3d.camera.x, r3d.camera.y, r3d.camera.z, r3d.camera.sinYaw, 0.0f, r3d.camera.cosYaw);
	tools.update(r3d);
}


void Player::draw(ws::Window &window)
{
	if(gameState != GameState::GAMEPLAY) return;
	tools.draw(window);
}