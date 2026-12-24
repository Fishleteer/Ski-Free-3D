#include "weapon.h"

class Tools
{
	public:
	std::unique_ptr<Gun> gun;
	
	Tools();
	void update(Renderer &r3d);
	void draw(ws::Window &window);
	
	void callCreature();
};
