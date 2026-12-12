#include "engine.h"

#include <algorithm>

ws::Vec3f lerpVec3(const ws::Vec3f& a, const ws::Vec3f& b, float t)
{
    return {
        a.x + (b.x - a.x) * t,
        a.y + (b.y - a.y) * t,
        a.z + (b.z - a.z) * t
    };
}

// The sun is not a Light object: infinite distance/radius.
// Only direction normals matter.
ws::Vec3f sunLight = {0.5f, 0.8f, 0.5f};

std::vector<ws::Vec3f> lightColors =
{
    {0.05f, 0.05f, 0.15f}, // night 0
    {0.08f, 0.06f, 0.12f}, // pre-dawn 1
    {1.0f,  0.5f,  0.2f }, // dawn 2
    {1.0f,  0.85f, 0.6f }, // morning soft golden-yellow 3
    {1.0f,  0.95f, 0.8f }, // mid-morning warm white 4
    {0.95f, 0.95f, 1.0f }, // noon 5
    {1.0f,  0.9f,  0.7f }, // afternoon warmer white 6
    {1.0f,  0.7f,  0.3f }, // golden hour 7
    {1.0f,  0.4f,  0.1f }, // sunset 8
    {0.6f,  0.3f,  0.7f }, // dusk/twilight 9
    {0.2f,  0.2f,  0.6f }  // blue hour 10
};

ws::Vec3f lightColor = lightColors[0];

std::vector<std::unique_ptr<PointLight>> pointLights;

void makeSky(ws::Texture& tex, int width, int height)
{
    tex.create(width, height);

    ws::Vec3f topColor = {
        lightColor.x * 0.3f,
        lightColor.y * 0.3f,
        lightColor.z * 0.5f
    };
    ws::Vec3f bottomColor = {
        std::min(lightColor.x * 1.3f, 1.0f),
        std::min(lightColor.y * 1.3f, 1.0f),
        std::min(lightColor.z * 1.3f, 1.0f)
    };

    auto clamp01 = [](float v) { return v < 0 ? 0 : (v > 1 ? 1 : v); };
    topColor.x    = clamp01(topColor.x);
    topColor.y    = clamp01(topColor.y);
    topColor.z    = clamp01(topColor.z);
    bottomColor.x = clamp01(bottomColor.x);
    bottomColor.y = clamp01(bottomColor.y);
    bottomColor.z = clamp01(bottomColor.z);

    for (int x = 0; x < width; x++) {
        for (int y = 0; y < height; y++) {
            float t = (float)y / (float)height;
            ws::Vec3f color = lerpVec3(topColor, bottomColor, t);

            ws::Hue pixel(
                (int)(color.x * 255),
                (int)(color.y * 255),
                (int)(color.z * 255)
            );
            tex.setPixel(x, y, pixel);
        }
    }
}

ws::Hue getLighting(ws::Hue base, ws::Vec3f normal, ws::Vec3f position,float depth, float camVisible)
{

    float sunDiffuse = std::max(0.0f, normal.x * sunLight.x + 
                                     normal.y * sunLight.y + 
                                     normal.z * sunLight.z);
    float ambient = 0.25f;
    float sunBrightness = ambient + (1.0f - ambient) * sunDiffuse;
    ws::Vec3f sunColor = {
        sunBrightness * lightColor.x,
        sunBrightness * lightColor.y,
        sunBrightness * lightColor.z
    };

	ws::Vec3f totalLightColor = sunColor; 
	
    for(auto& pl : pointLights) 
	{
        ws::Vec3f dirToLight = pl->position - position;
        float dist = dirToLight.getDistance();
        if (dist < 0.0001f) continue;       // skip if light is exactly at the point

        ws::Vec3f dir = dirToLight / dist;
		
        // linear falloff inside the radius
        float t = std::clamp(dist / pl->radius, 0.0f, 1.0f);
		// quadratic falloff feels more natural
        float attenuation = 1.0f - t * t;    
        
        float pointDiffuse = std::max(0.0f, normal.x * dir.x + 
                                            normal.y * dir.y + 
                                            normal.z * dir.z);
        //add the diffuse contribution form this light to the color.
		ws::Vec3f pointContrib = pl->color * (pointDiffuse * pl->intensity * attenuation);
        totalLightColor += pointContrib;
    }	
	
	float lr = base.r * totalLightColor.x;
	float lg = base.g * totalLightColor.y;
	float lb = base.b * totalLightColor.z;
	
	//pull towards white - hot core burning white look.
	float peak = std::max({lr, lg, lb});
	if (peak > 255.0f) {
		// 0 = just at the clip point, 1 = 2× overexposed
		float burn = std::min((peak - 255.0f) / 255.0f, 1.0f);
		lr += (255.0f - lr) * burn;
		lg += (255.0f - lg) * burn;
		lb += (255.0f - lb) * burn;
	}

	ws::Hue litColor(
		(int)std::clamp(lr, 0.0f, 255.0f),
		(int)std::clamp(lg, 0.0f, 255.0f),
		(int)std::clamp(lb, 0.0f, 255.0f)
	);


	ws::Hue::HSV hsv = litColor.toHSV();

	float fogFactor = 1.0f - std::clamp(depth / camVisible, 0.0f, 1.0f);
	
	//desaturate
	hsv.s *= fogFactor;
    
/* 	//darkening fog
	const float darkTarget = 0.05f; // minimum brightness when fully fogged
    hsv.v = hsv.v * fogFactor + darkTarget * (1.0f - fogFactor);
	 */
	ws::Hue finalColor = hsv.toHue();
	finalColor.a = base.a;
	return finalColor;
}

PointLight* makePointLight(ws::Vec3f position,ws::Vec3f color,float intensity,float radius)
{
	pointLights.push_back(std::make_unique<PointLight>());
	pointLights.back()->position = position;
	pointLights.back()->color = color;
	pointLights.back()->intensity = intensity;
	pointLights.back()->radius = radius;
	return pointLights.back().get();
}