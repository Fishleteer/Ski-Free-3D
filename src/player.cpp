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
	light = makePointLight({0,0,0},{1.0f, 0.7f, 0.3f},0.2,500);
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


void Player::update(Camera &camera,ws::Window &window,Map &map)	
{
	camera.getTrigs();
	float floor = map.getHillHeight(camera.x,camera.z) - 50;
	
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
	
	static const float mouseSensitivityYaw = 0.005f;
	static const float mouseSensitivityPitch = 0.005f;

	static ws::Vec2i lastMousePos{};
	static bool hasLastMouse = false;

	ws::Vec2i currentMousePos = Input::getPosition();
	
	if(!hasLastMouse || !window.hasFocus())
	{
		//first frame
		lastMousePos = currentMousePos;
		hasLastMouse = true;		
	}
	else
	{
		int deltaX = currentMousePos.x - lastMousePos.x;
		int deltaY = currentMousePos.y - lastMousePos.y;

		// get rid of one-frame jumps from accumilated deltas.
		constexpr int maxDelta = 200;
		if(std::abs(deltaX) <= maxDelta && std::abs(deltaY) <= maxDelta)
		{
			camera.yaw   += deltaX * mouseSensitivityYaw;
			camera.pitch += deltaY * mouseSensitivityPitch;
			camera.pitch  = std::clamp(camera.pitch, -1.57f, 1.57f);
		}
	}
	lastMousePos = currentMousePos;
	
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