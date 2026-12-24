#ifndef FLOW_H
#define FLOW_H



#ifdef PIXRUN_H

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
	std::istream *streamPtr = nullptr;
	
	bool readFromStream(std::istream &stream,int &totalFrames)
	{
		entries.clear();
        if(!stream) return false;		
		
		streamPtr = &stream;
		
		//read header
		uint16_t vmajor,vminor;
		stream.read(reinterpret_cast<char*>(&vmajor),sizeof(vmajor));
		stream.read(reinterpret_cast<char*>(&vminor),sizeof(vminor));
		
		if(versionMajor != vmajor || versionMinor != vminor)
		{
			std::cerr << "Flow: Versions do not match! File version: " << vmajor << "." << vminor << " Header version: " << versionMajor << "." << versionMinor << std::endl;
			return false;
		}
		
		uint32_t m_totalFrames = 0;
		stream.read(reinterpret_cast<char*>(&m_totalFrames),sizeof(m_totalFrames));
		totalFrames = m_totalFrames;
		uint32_t totalEntries = 0;
		stream.read(reinterpret_cast<char*>(&totalEntries),sizeof(totalEntries));
		
		if(totalEntries == 0)
			return false;
		
		//read files
		for(int a=0;a < totalEntries;a++)
		{
			uint32_t frame = 0;
			uint32_t dataSize = 0;

			stream.read(reinterpret_cast<char*>(&frame), sizeof(frame));
			stream.read(reinterpret_cast<char*>(&dataSize),sizeof(dataSize));
			if(!stream) return false;
			
			//read pixrun image
			FrameEntry entry;
			entry.offset = stream.tellg();   // current position = start of compressed data
			entry.size   = dataSize;

			// skip the compressed data
			stream.seekg(dataSize, std::ios::cur);
			
			entries[frame] = entry;
		}
		return true;
	}
	
	bool readFromFile(const std::string& path, int& framesCount)
	{
		std::ifstream file(path, std::ios::binary);
		return readFromStream(file, framesCount);
	}
	
	
	bool getFrameTexture(int frame, PIXRUN::Surface surface)
	{
		if(!streamPtr)
			return false;
		
		auto it = entries.find(frame);
		if (it == entries.end())
			return false;

		const FrameEntry& entry = it->second;
		streamPtr->seekg(entry.offset);
		if(!streamPtr)
			return false;
		
		PIXRUN::readFromStream(*streamPtr,surface);
		return true;
	}

	#ifdef WINSIMPLE_HPP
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
		
		// remember where the count lives, write a placeholder for now
		const std::streampos countPos = out.tellp();
		uint32_t totalCrops = 0;
		out.write(reinterpret_cast<const char*>(&totalCrops), sizeof(totalCrops));
		
		uint32_t written = 0;
		for(auto& c : crops)
		{
			
			if(c.frame < 0 || c.frame >= static_cast<int>(texturePaths.size()))
			{
				std::cerr << "Skipping invalid crop (frame " << c.frame << ")\n";
				continue;
			}
			
			std::cerr << "Writing (" << texturePaths[c.frame] << ")\n";
			
			//create an empty texture and copy the crop to it while preserving empty space.
			ws::Texture source;
			if(!source.loadFromFile(texturePaths[c.frame]))
			{
				std::cerr << "Failed to open image " << "(" + texturePaths[c.frame] + ")! Quitting..." << std::endl;
				continue;
			}
			
			ws::IntRect r = c.rect;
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
			PIXRUN::write(result.getBITS(),result.getSize().x,result.getSize().y,file);
			
			uint32_t uframe = static_cast<uint32_t>(c.frame);
			out.write(reinterpret_cast<const char*>(&uframe),sizeof(uframe));
			
			uint32_t dataSize = static_cast<uint32_t>(file.size());
			out.write(reinterpret_cast<const char*>(&dataSize),sizeof(dataSize));
			
			//write pixrun image
			out.write(reinterpret_cast<const char*>(file.data()),file.size());			
			++written;
		}

		out.seekp(countPos);
		out.write(reinterpret_cast<const char*>(&written), sizeof(written));

		out.flush();
		if(!out)
		{
			std::cerr << "Flow: write failed\n";
			return;
		}
		out.close();
	}
	
	
	#endif
};


#ifdef WINSIMPLE_HPP
class Flow
{
	public:
	ws::Timer timer;
	FlowReadWrite data;	
	
	private:

	double elapsed = 0;//extra time when time exceeds delay.
	bool loops = false;
	float delay = 0.15;
	int totalFrames = 0;
	bool m_clears = true;
	int currentFrame = 0;
	bool freshFrame = false;
	std::string state = "stopped";

    std::unique_ptr<ws::Texture> ownedCanvas;   // default texture
    ws::Texture* activeCanvas = nullptr; // owned or external
	
	std::unique_ptr<std::ifstream> ownedStream; 
	std::istream *streamPtr = nullptr;
	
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
	
	std::istream *getStream()
	{return streamPtr;}
	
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
	
	
	private:
	void getFrame(int frame)
	{
		ws::Texture &s = *activeCanvas;
		data.getFrameTexture(frame,PIXRUN::Surface(s.getBITS(),s.getSize().x,s.getSize().y,[&s](int w,int h) -> void* {s.create(w,h);return s.getBITS();}));
	}
	public:
	
	
	bool openFromStream(std::istream &stream)
	{
		if(!stream)
			return false;
		streamPtr = &stream;
		if(!data.readFromStream(*streamPtr,totalFrames))
			return false;
		getFrame(0);
		return true;
	}
	
	bool openFromFile(std::string path)
	{
		if(!activeCanvas)
			return false;
		ownedStream = std::make_unique<std::ifstream>(path, std::ios::binary);
		if (!*ownedStream) return false;
		return openFromStream(*ownedStream);
	}
	void start(float delay = 0.15)
	{	
		if(!streamPtr || !activeCanvas)
			return;
		this->delay = delay;
		state = "playing";
		timer.restart();
		currentFrame = 0;      
		getFrame(0);
	}
	void stop()
	{
		state = "stopped";
		timer.restart();
		currentFrame = 0;
		if(!activeCanvas)
			return;
		getFrame(0);
	}
	
	void pause()
	{state = "paused";}
	
	void unpause()
	{state = "playing";timer.restart();}
	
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
		freshFrame = false;
		if(!activeCanvas || !streamPtr || state != "playing" || delay <= 0 || totalFrames <= 0)
			return;

		elapsed += timer.getSeconds();
		timer.restart();

		long long steps = static_cast<long long>(elapsed / delay);
		if(steps <= 0)
			return;
		elapsed -= steps * delay; //keep the remainder

		long long target = currentFrame + steps;
		bool wrapped = false;
		if(target >= totalFrames)
		{
			if(loops)
			{
				target %= totalFrames;
				wrapped = true;
			}
			else
			{
				target = totalFrames - 1;
				state = "stopped";
			}
		}

		auto clear = [this]()
		{
			//trying to memset a clear - tested and accepted 12/6/2026
			memset(activeCanvas->getBITS(),0,(size_t)activeCanvas->getSize().x * activeCanvas->getSize().y * 4);
		};

		if(m_clears)
		{
			//canvas is wiped anyway, so jump straight to the target
			clear();
			getFrame(static_cast<int>(target));
		}
		else
		{
			//frames are deltas: skip *displaying* them, but still apply each one
			int first = currentFrame + 1;
			if(wrapped)
			{
				clear(); //frame 0 is the full base image
				first = 0;
			}
			for(int f = first; f <= target; f++)
				getFrame(f);
		}

		currentFrame = static_cast<int>(target);
		freshFrame = true;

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
		
		//The texture must be the size of the full flow's canvas for all frames consistently.
		//Under the hood: pixrun skips replacing pixels if the source from the flow is 100% transparent
		//Only colored or semi-transparent changes replace the pixels that they cover.
		//Because pixrun does not draw transparency, it is as if pixrun is only drawing changes and is drawing directly to canvas without clearing.
		//This is by design.		
	
	}
	
};
#endif
#endif
#endif