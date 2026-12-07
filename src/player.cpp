#include <cmath>
#include <algorithm>
#include <engine.h>
#include "player.h"
#include "map.h"
#include "assets.h"
#include "weapon.h"


void Player::init(Assets &assets)
{
	light = makePointLight({0,0,0},{1.0f, 0.7f, 0.3f},0.2,500);
	gun = std::make_unique<Musket>(assets);
}


void Player::update(Camera &camera,ws::Window &window,Map &map)	
{
	camera.getTrigs();
	float floor = map.getHillHeight(camera.x,camera.z) - 50;
	
	//incrementally reach that position for smooth movement.
	camera.y += (floor - camera.y) * 0.6;
	
	camera.z += velocity.z;
	camera.x += velocity.x;
	camera.y += velocity.y;
	
	velocity.x *= 0.95;
	velocity.z *= 0.95;
	
	
	float constSpeed = 2;
	
	if(ws::Global::getButton('W'))
	{
		velocity.x =  camera.sinYaw * constSpeed;
		velocity.z =  camera.cosYaw * constSpeed;
	}
	if(ws::Global::getButton('S'))
	{
		velocity.x = -camera.sinYaw * constSpeed;
		velocity.z = -camera.cosYaw * constSpeed;
	}
	if(ws::Global::getButton('A'))
	{
		velocity.x = -camera.cosYaw * constSpeed;
		velocity.z =  camera.sinYaw * constSpeed;
	}
	if(ws::Global::getButton('D'))
	{
		velocity.x =  camera.cosYaw * constSpeed;
		velocity.z = -camera.sinYaw * constSpeed;
	}	


	static const float mouseSensitivityYaw = 0.005f;
	static const float mouseSensitivityPitch = 0.005f;

	static ws::Vec2i lastMousePos{};
	static bool hasLastMouse = false;

	ws::Vec2i currentMousePos = ws::Global::getMousePos();
	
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
	
	
	gun->updateGun();
}


void Player::draw(ws::Window &window)
{
	gun->drawGun(window);
}