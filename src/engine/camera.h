#ifndef CAMERA_H
#define CAMERA_H

#include "engine.h"
#include <cmath>


class Camera
{
	public:
	
	double x=0,y=0,z=0;
	float yaw = 0;
	float pitch = 0;
	float roll = 0;
	
	int perspective = 300;
	int visible = 800;
	
	double sinYaw = 0;
	double cosYaw = 0;
	double sinPitch = 0;
	double cosPitch = 0;
	double sinRoll = 0;
	double cosRoll = 0;
	

	Camera(double x = 0,double y = 0,double z = 0);
	void getTrigs();	
	bool project(float x,float y,float z,float &screenX,float &screenY,float &scale);
	ws::Vec3f unproject(float screenX, float screenY, float depth);	
	Camera(const ws::Vec3f&) = delete;
	Camera& operator=(const ws::Vec3f&) = delete;
};

#endif