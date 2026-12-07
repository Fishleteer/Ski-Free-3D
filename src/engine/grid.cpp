
#include "grid.h"
#include "renderer.h"

#include <algorithm>
#include <cmath>




long long Grid::key(float x, float z) const
{
	return ((long long)(int)std::floor(x / cellSize) << 32)
		 ^ (unsigned int)(int)std::floor(z / cellSize);
}

void Grid::addRender(Render* r)
{
	if(!r || r->cell) return;
	r->cell = key(r->x, r->z);
	cells[*r->cell].push_back(r);
}

void Grid::removeRender(Render* r)
{
	if(!r || !r->cell) return;
	auto it = cells.find(*r->cell);
	if(it != cells.end())
	{
		auto& v = it->second;
		auto  f = std::find(v.begin(), v.end(), r);
		if(f != v.end()) { *f = v.back(); v.pop_back(); }
		if(v.empty()) cells.erase(it);
	}
	r->cell.reset();
}

void Grid::updateRender(Render* r)
{
	if(!r) return;
	long long k = key(r->x, r->z);
	if(r->cell == k) return;
	removeRender(r);                // no-op if not in grid
	r->cell = k;
	cells[k].push_back(r);
}

std::vector<Render*> Grid::getNearby(float x, float z, float visible)
{
    std::vector<Render*> out;
    if(visible <= 0.0f) return out;

    int gx0 = (int)std::floor((x - visible) / cellSize);
    int gx1 = (int)std::floor((x + visible) / cellSize);
    int gz0 = (int)std::floor((z - visible) / cellSize);
    int gz1 = (int)std::floor((z + visible) / cellSize);

    for(int cz = gz0; cz <= gz1; ++cz)
    for(int cx = gx0; cx <= gx1; ++cx)
    {
        long long k = ((long long)cx << 32) ^ (unsigned int)cz;
        auto it = cells.find(k);
        if(it != cells.end())
            out.insert(out.end(), it->second.begin(), it->second.end());
    }
    return out;
}
