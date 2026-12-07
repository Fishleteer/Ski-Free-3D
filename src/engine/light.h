#ifndef LIGHT_H
#define LIGHT_H

#include <vector>
#include <memory>

#include "engine.h"

ws::Vec3f lerpVec3(const ws::Vec3f& a, const ws::Vec3f& b, float t);
void makeSky(ws::Texture& tex, int width, int height);
ws::Hue getLighting(ws::Hue base, ws::Vec3f normal, ws::Vec3f position,
                    float depth, float camVisible);

extern ws::Vec3f sunLight;
extern std::vector<ws::Vec3f> lightColors;
extern ws::Vec3f lightColor;

struct PointLight
{
    ws::Vec3f position;
    ws::Vec3f color;
    float intensity;
    float radius;   // distance at which light fades to zero
};

extern std::vector<std::unique_ptr<PointLight>> pointLights;

PointLight* makePointLight(ws::Vec3f position,ws::Vec3f color,float intensity,float radius);

#endif