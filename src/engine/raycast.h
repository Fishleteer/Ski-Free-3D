#pragma once

#include "renderer.h"

struct Render;
class Renderer;
namespace Ray
{
	extern bool boundingSphere(const Render& r,ws::Vec3f& center,float& radius);
	extern Render* castRay(Renderer &renderer,ws::Vec3f from,float range,ws::Vec3f to,Render* ignore = nullptr);
}