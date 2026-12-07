#ifndef FLOW_H
#define FLOW_H

#include "pixrun.h"



class FlowReadWrite
{
	public:
	struct FrameEntry 
	{
		uint64_t offset;   
		uint32_t size;
	};
	std::unordered_map<int,FrameEntry> entries;
	
	uint16_t versionMajor = 2;
	uint16_t versionMinor = 1;
	
	bool readFlow(std::string path,Ark &ark,int &totalFrames)
	{
		entries.clear();
		auto it = ark.m_entries.find(path);
        if(it == ark.m_entries.end()) 
			return false;
		
        ark.m_file.seekg(it->second.offset);

		
		
		
		//read header
		
		uint16_t vmajor,vminor;
		ark.m_file.read(reinterpret_cast<char*>(&vmajor),sizeof(vmajor));
		ark.m_file.read(reinterpret_cast<char*>(&vminor),sizeof(vminor));
		
		if(versionMajor != vmajor || versionMinor != vminor)
		{
			std::cerr << "Flow: Versions do not match! File version: " << vmajor << "." << vminor << " Header version: " << versionMajor << "." << versionMinor << std::endl;
			return false;
		}
		
		uint32_t m_totalFrames = 0;
		ark.m_file.read(reinterpret_cast<char*>(&m_totalFrames),sizeof(m_totalFrames));
		totalFrames = m_totalFrames;
		uint32_t totalEntries = 0;
		ark.m_file.read(reinterpret_cast<char*>(&totalEntries),sizeof(totalEntries));
		
		if(totalEntries == 0)
			return false;
		
		//read files
		for(int a=0;a < totalEntries;a++)
		{
			uint32_t frame = 0;
			uint32_t dataSize = 0;

			ark.m_file.read(reinterpret_cast<char*>(&frame), sizeof(frame));
			ark.m_file.read(reinterpret_cast<char*>(&dataSize),sizeof(dataSize));
			if(!ark.m_file) return false;
			
			//read pixrun image
			FrameEntry entry;
			entry.offset = ark.m_file.tellg();   // current position = start of compressed data
			entry.size   = dataSize;

			// skip the compressed data
			ark.m_file.seekg(dataSize, std::ios::cur);
			
			entries[frame] = entry;
		}
		return true;
	}
	
	
	bool getFrameTexture(int frame, Ark &ark, ws::Texture &outTexture,bool resize = false)
	{
		auto it = entries.find(frame);
		if (it == entries.end())
			return false;

		const FrameEntry& entry = it->second;
		ark.m_file.seekg(entry.offset);
		if(!ark.m_file)
			return false;
		return PIXRUN::readFromStream(ark.m_file, outTexture,resize);
	}

	struct Crop
	{
		int frame = -1;
		ws::IntRect rect = {0,0,0,0};
	};
	std::vector<Crop> crops;

	void autoCrop(std::vector<std::string> &texturePaths,float tolerance = 0)
	{
		std::cerr << "Auto Cropping" << std::endl;
		
		crops.clear();
		if(texturePaths.empty())
			return;
		
		ws::Texture last,now;
		if(!now.loadFromFile(texturePaths[0]))
		{
			std::cerr << "Failed to load first image for cropping! (" + texturePaths[0] + ")" << std::endl;
			return;
		}
		
		
		//frame 0 - full image
		std::cerr << "First Image Added" << std::endl;
		crops.push_back({0,{0,0,now.getSize().x,now.getSize().y}});
		for(int a=1;a < texturePaths.size();a++)
		{
			std::cerr << "Cropping (" << texturePaths[a] << ")" << std::endl;
			if(!last.loadFromFile(texturePaths[a-1]))
				continue;
			if(!now.loadFromFile(texturePaths[a]))
				continue;
			
			std::vector<ws::Vec2i> diff;
			
			for(int x=0;x < now.getSize().x;x++)
			for(int y=0;y < now.getSize().y;y++)
			{
				ws::Hue n = now.getPixel(x,y);
				ws::Hue l = last.getPixel(x,y);
				
				float vary = std::sqrt( 
				(n.r - l.r)*(n.r - l.r) +
				(n.g - l.g)*(n.g - l.g) +
				(n.b - l.b)*(n.b - l.b));
				
				if(vary > tolerance)
					diff.push_back({x,y});
			}

			if(diff.empty())
				continue;
			
			int left   = diff[0].x;
			int right  = diff[0].x;
			int top    = diff[0].y;
			int bottom = diff[0].y;			
			for(auto& v : diff)
			{
				if(v.x < left)
					left = v.x;
				if(v.x > right)
					right = v.x;
				if(v.y < top)
					top = v.y;
				if(v.y > bottom)
					bottom = v.y;
			}
			
			left = std::max(0,left);
			top = std::max(0,top);
			right = std::min(right,now.getSize().x-1);
			bottom = std::min(bottom,now.getSize().y-1);

			int width = right - left + 1;
			int height = bottom - top + 1;
			
			//Non self cleaning replacement rect method. Uses full size canvas and places rect onto that canvas. 
			//Exploits the fact that pixruns ignore total transparency.
			//Storing as ful canvas size avoids resizing texture per frame or double drawing per frame.
			//Intentionally store back only the changes instead of storing back a replacement rect.
			if(width > 0 && height > 0)
				crops.push_back({a,{left,top,width,height}});
			
		}
		
	}

	void writeFlow(std::vector<std::string> &texturePaths,std::string outName)
	{
		std::ofstream out(outName,std::ios::binary);
		
		out.write(reinterpret_cast<const char*>(&versionMajor), sizeof(versionMajor));
		out.write(reinterpret_cast<const char*>(&versionMinor), sizeof(versionMinor));		
		
		//header
		uint32_t totalFrames = static_cast<uint32_t>(texturePaths.size());
		out.write(reinterpret_cast<const char*>(&totalFrames),sizeof(totalFrames));
		
		uint32_t totalCrops = static_cast<uint32_t>(crops.size());
		out.write(reinterpret_cast<const char*>(&totalCrops),sizeof(totalCrops));

		
		for(int a=0;a<crops.size();a++)
		{
			std::cerr << "Writing (" << texturePaths[a] << ")" << std::endl;
			if(crops[a].frame < 0 || crops[a].frame >= texturePaths.size())
				continue;
			int frame = crops[a].frame;
			ws::IntRect r = crops[a].rect;
			
			//create an empty texture and copy the crop to it while preserving empty space.
			ws::Texture source;
			if(!source.loadFromFile(texturePaths[frame]))
			{
				std::cerr << "Failed to open image " << "(" + texturePaths[frame] + ")! Quitting..." << std::endl;
				system("pause");
				exit(0);
				continue;
			}
			
			//create a full sized canvas of transparency(pixrun will skip drawing transparency and will compress when writing it.)
			//Copy a specific changed rect from the source frame (this is not including any replacement rect for the previous frame because this is an entirely different render method.)
			//(this is faster because having different sized pixrun textures would require resizing the texture per frame)
			//Draw a rect from the source to the canvas.
			//Save as pixrun.
			ws::Texture result;
			result.create(source.getSize().x,source.getSize().y,ws::Hue::transparent);
			ws::Sprite sprite(source);
			sprite.setTextureRect(r);
			sprite.setPosition(r.left,r.top);
			sprite.Blt(result);
			
			std::vector<uint8_t> file;
			PIXRUN::write(result,file);
			
			uint32_t uframe = static_cast<uint32_t>(frame);
			out.write(reinterpret_cast<const char*>(&uframe),sizeof(uframe));
			
			uint32_t dataSize = static_cast<uint32_t>(file.size());
			out.write(reinterpret_cast<const char*>(&dataSize),sizeof(dataSize));
			
			//write pixrun image
			out.write(reinterpret_cast<const char*>(file.data()),file.size());			
			
		}

		out.close();
	}
};


class Flow
{
	public:
	ws::Timer timer;
	FlowReadWrite data;	
	
	private:
	Ark *ark = nullptr;
	bool loops = false;
	float delay = 0.15;
	int totalFrames = 0;
	bool m_clears = true;
	int currentFrame = 0;
	bool freshFrame = false;
	std::string state = "stopped";

    std::unique_ptr<ws::Texture> ownedCanvas;   // default texture
    ws::Texture* activeCanvas = nullptr; // owned or external
	
	public:
	
	Flow()
	{
		//since the default canvas is under a unique pointer, 
		//it wont move and therefore wont break activeCanvas's reference to it.
        ownedCanvas = std::make_unique<ws::Texture>();
        ownedCanvas->create(1, 1);
        activeCanvas = ownedCanvas.get();
	}
	
	FlowReadWrite &getFlowData()
	{return data;}
	
	void setCanvas(ws::Texture &tex)
	{activeCanvas = &tex;}
	
	ws::Texture& getCanvas()
	{return *activeCanvas;}
	
	Ark *getArk()
	{return ark;}
	
	void setArk(Ark &a)
	{ark = &a;}
	
	int getTotalFrames()
	{return totalFrames;}
	
	void setCurrentFrame(int frame)
	{currentFrame = frame;}
	
	int getCurrentFrame()
	{return currentFrame;}
	
	void setLooped(bool b=true)
	{loops = b;}
	
	bool getLooping()
	{return loops;}
	
	std::string getState()
	{return state;}
	
	
	
	bool open(std::string path,Ark &ark)
	{
		if(!activeCanvas)
			return false;
		this->ark = &ark;
		if(!data.readFlow(path,ark,totalFrames))
			return false;
		data.getFrameTexture(0,ark,*activeCanvas,true);//since it is set true, resize is automatic.
		return true;
	}
	void start(float delay = 0.15)
	{	
		if(!ark || !activeCanvas)
			return;
		this->delay = delay;
		state = "playing";
		timer.restart();
		currentFrame = 0;      
		data.getFrameTexture(0,*ark,*activeCanvas);
	}
	void stop()
	{
		state = "stopped";
		timer.restart();
		currentFrame = 0;
		if(!activeCanvas)
			return;
		data.getFrameTexture(0,*ark,*activeCanvas);
	}
	
	void pause()
	{state = "paused";}
	
	void unpause()
	{state = "playing";}
	
	void setDelay(float d)
	{delay = d;}
	
	float getDelay()
	{return delay;}
	
	bool isFreshFrame()
	{return freshFrame;}
	
	//Reason to not clear? If having a fully animated scene with background, clearing is unnecessary overhead.
	void setClears(bool clears = true)
	{m_clears = clears;}
	
	bool getClears()
	{return m_clears;}
	
	void useOwnedCanvas() 
	{ activeCanvas = ownedCanvas.get(); }
	
	void update()
	{
		if(!activeCanvas) return;
		
		freshFrame = false;
		if(state != "playing")
			return;
		if(!ark)
			return;
		if(timer.getSeconds() > delay)
		{
			ws::Timer tempTimer;
			currentFrame++;
			if(currentFrame >= totalFrames)
			{
				if(loops)
					currentFrame = 0;
				else
				{
					currentFrame = totalFrames-1;
					state = "stopped";
				}
			}
			timer.restart();
			
			//12/6/2026 comment
			//{
			//This is only going to work for fully animated scenes that have non-transparent background baked into the animation.
			//The difference in background change fixes the leftover data from previous frames.
			
			//Solution for non fully animated scenes?
			// I guess add here a way to choose what texture to draw to. 
			//That would allow drawing to the window, which would be cleared 
			//more efficiently than a texture.
			//Or memset a clear to a regular texture
			//}
			
			//trying to memset a clear - tested and accepted 12/6/2026
			if(m_clears)
				memset(activeCanvas->getBITS(),0,(size_t)activeCanvas->getSize().x * activeCanvas->getSize().y * 4);
			
			//The texture must be the size of the full flow's canvas for all frames consistently.
			//Under the hood: pixrun skips replacing pixels if the source from the flow is 100% transparent
			//Only colored or semi-transparent changes replace the pixels that they cover.
			//Because pixrun does not draw transparency, it is as if pixrun is only drawing changes and is drawing directly to canvas without clearing.
			//This is by design.
			data.getFrameTexture(currentFrame,*ark,*activeCanvas,true);
			freshFrame = true;
		}
	}
	
};
	
#endif