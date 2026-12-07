#ifndef GRID_H
#define GRID_H

#include <vector>
#include <unordered_map>

struct Render;

class Grid
{
	public:
    float cellSize = 200.0f;
    std::unordered_map<long long, std::vector<Render*>> cells;

    long long key(float x, float z) const;

    void addRender(Render* r);

    void removeRender(Render* r);

    void updateRender(Render* r);

    std::vector<Render*> getNearby(float x, float z, float visible);
};

#endif