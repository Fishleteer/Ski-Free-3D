#ifndef PIXRUN_H
#define PIXRUN_H


#include <winsimple.hpp>
#include <fstream>
#include <cstdint> 
#include <utility>
#include <algorithm>
#include "fishleteer_ark.hpp"
#include "lz4.h"

namespace PIXRUN // V2.0 - uses full RLE + removal of full transparency as opposed to V1.0 being just removal of transparency.
{
	inline uint16_t versionMajor = 2;
	inline uint16_t versionMinor = 1;
	inline bool debug = false;
	
	inline bool readFromStream(std::istream& in, ws::Texture& texture, bool resizeTexture = false);
	
	inline bool readFromArk(std::string filename,Ark &ark,ws::Texture &texture,bool resizeTexture = false)
	{
        auto it = ark.m_entries.find(filename);
        if(it == ark.m_entries.end())
        {
			std::cerr << "Pixrun Error: Could not find a file data at (" << filename << ")" << std::endl;
			return false;
		}

        ark.m_file.seekg(it->second.offset);
        if(!ark.m_file)
        {
			std::cerr << "Pixrun Error: Failed to open file at (" << filename << ")" << std::endl;
			return false;
		}

        return readFromStream(ark.m_file, texture, resizeTexture);
	}
	
	inline bool readFromStream(std::istream& in, ws::Texture& texture, bool resizeTexture)
	{
		if(!texture.isValid())
		{
			texture.create(1,1);
			resizeTexture = true;
		}
		//streaming
		
		uint16_t vmajor,vminor;
		in.read(reinterpret_cast<char*>(&vmajor), sizeof(vmajor));
		in.read(reinterpret_cast<char*>(&vminor), sizeof(vminor));
		
		if(vmajor != versionMajor || vminor != versionMinor)
		{
			std::cerr << "PIXRUN: Version does not match! File version: " << vmajor << "." << vminor << " Header Version: " << versionMajor << "." << versionMinor << std::endl;
			std::cerr << "If pixrun.h supports this file through fallback versioning, you might have to remove this version check to allow older versions to be used." << std::endl;
		}
		
		uint64_t origSize, compressedSize;
		in.read(reinterpret_cast<char*>(&origSize), sizeof(origSize));
		in.read(reinterpret_cast<char*>(&compressedSize), sizeof(compressedSize));
	
		std::vector<char> compressedData;
		std::vector<char> rawData;
		compressedData.resize(compressedSize);
		rawData.resize(origSize);


		in.read(compressedData.data(), compressedSize);

		if(!in) 
		{
			std::cerr << "PIXRUN: Failed to read compressed data, only " << in.gcount() << " bytes read" << std::endl;
			return false;
		}
		
		int decompressedSize = LZ4_decompress_safe(
			compressedData.data(), 
			rawData.data(), 
			static_cast<int>(compressedSize),   
			static_cast<int>(origSize)          
		);
		if(decompressedSize < 0 || static_cast<uint64_t>(decompressedSize) != origSize)
		{
			std::cerr << "PIXRUN: Failed decompress!" << std::endl;
			return false; // Decompression failed		
		}

		
		const uint8_t* ptr = reinterpret_cast<const uint8_t*>(rawData.data());
		
		uint32_t entryCount;
		memcpy(&entryCount, ptr, 4); ptr += 4;

		uint16_t imgWidth, imgHeight;
		memcpy(&imgWidth, ptr, 2); ptr += 2;
		memcpy(&imgHeight, ptr, 2); ptr += 2;		
		
		
		if(PIXRUN::debug)
			std::cout << "runsCount=" << entryCount << ", imgWidth=" << imgWidth << ", imgHeight=" << imgHeight << std::endl;
		
		if(!texture.isFastDIB())
		{
			std::cerr << "Not a fast DIB Texture!" << std::endl;
			return false;
		}
		

		if(resizeTexture && (texture.getSize().x != imgWidth || texture.getSize().y != imgHeight))
		{
			ws::Texture contents;
			contents = texture;
			texture.create(imgWidth,imgHeight);
			if(!texture.isValid() || !texture.isFastDIB())
			{
				std::cerr << "PIXRUN: Failed to recreate texture at requested size!" << std::endl;
				return false;
			}
			ws::Sprite sprite(contents);
			sprite.drawBlend(texture);
		}
		
		uint8_t* pixelBuffer = static_cast<uint8_t*>(texture.getBITS());
		if(!pixelBuffer) return false;		

		const int texWidth = texture.getSize().x;
		const int texHeight = texture.getSize().y;

		if(texWidth == imgWidth && texHeight == imgHeight)
		{
			uint32_t pixelIndex = 0;
			const uint32_t totalPixels = texWidth * texHeight;
			uint32_t* dst = reinterpret_cast<uint32_t*>(pixelBuffer);

			for (uint32_t i = 0; i < entryCount; ++i)
			{
				uint32_t runLength, color;
				memcpy(&runLength, ptr, 4); ptr += 4;
				memcpy(&color,     ptr, 4); ptr += 4;
				
				if(((color >> 24) & 0xffu) == 0u)
				{
					//100% transparent. 
					//This is an intentional design choice
					//make 100% transparent mean that no underlying colors should be replaced. 
					//This allows Flow to store full canvas at a stable size with only changed data placed on that canvas. 
					pixelIndex += runLength;
					if(pixelIndex >= totalPixels) break;
					continue;
				}
				
				// stored as R | G<<8 | B<<16 | A<<24, convert to BGRA byte order
				uint32_t bgral = ((color & 0x00FF0000) >> 16) |   // b
								 (color & 0x0000FF00)        |   // g
								 ((color & 0x000000FF) << 16) |   // r
								 (color & 0xFF000000);            // a

				uint32_t remaining = totalPixels - pixelIndex;
				if(runLength > remaining) runLength = remaining;

				std::fill_n(dst + pixelIndex, runLength, bgral);
				pixelIndex += runLength;

				if(pixelIndex >= totalPixels) break;
			}
			return true;
		}


		//FALLBACK for differing texture size. - slower

 		uint32_t imgX = 0, imgY = 0;

		for(uint32_t i = 0; i < entryCount; ++i)
		{
			uint32_t runLength;
			memcpy(&runLength, ptr, 4); ptr += 4;

			uint32_t color;
			memcpy(&color, ptr, 4); ptr += 4;

			uint8_t r =  color        & 0xFF;
			uint8_t g = (color >>  8) & 0xFF;
			uint8_t b = (color >> 16) & 0xFF;
			uint8_t a = (color >> 24) & 0xFF;

			for(uint32_t j = 0; j < runLength; ++j)
			{
				if(imgY >= imgHeight) break;

				if(imgX < static_cast<uint32_t>(texWidth) &&
				   imgY < static_cast<uint32_t>(texHeight))
				{
					size_t destOffset = (static_cast<size_t>(imgY) * texWidth + imgX) * 4;
					pixelBuffer[destOffset + 0] = b;
					pixelBuffer[destOffset + 1] = g;
					pixelBuffer[destOffset + 2] = r;
					pixelBuffer[destOffset + 3] = a;
				}

				imgX++;
				if(imgX >= imgWidth) { imgX = 0; imgY++; }
			}
			if(imgY >= imgHeight) break;
		}		
		return true; 		
	}
	
	
	inline bool write(ws::Texture &texture,std::ostream& outStream)
	{
		std::stringstream memoryStream(std::ios::binary | std::ios::in | std::ios::out);

		uint32_t totalPixels = texture.getSize().x * texture.getSize().y;
		uint32_t skipCounter = 0;          // number of transparent pixels seen since last non‑transparent
		
		std::vector<std::pair<uint32_t,ws::Hue>> entries;
		entries.reserve(totalPixels);
		
		
		uint32_t a = 0;
		while(a < totalPixels)
		{
			ws::Hue pixel = texture.getPixel(static_cast<int>(a));
			uint32_t runLength = 1;

			while(a + runLength < totalPixels)
			{
				ws::Hue next = texture.getPixel(static_cast<int>(a + runLength));
				if(next.r != pixel.r || next.g != pixel.g ||
				   next.b != pixel.b || next.a != pixel.a)
					break;
				++runLength;
			}

			entries.emplace_back(runLength, pixel);
			a += runLength;
		}
		
		// Write data header
		uint32_t skipTotal = static_cast<uint32_t>(entries.size());
		memoryStream.write(reinterpret_cast<const char*>(&skipTotal), sizeof(skipTotal));

		uint16_t width = static_cast<uint16_t>(texture.getSize().x);
		uint16_t height = static_cast<uint16_t>(texture.getSize().y);
		memoryStream.write(reinterpret_cast<const char*>(&width), sizeof(width));
		memoryStream.write(reinterpret_cast<const char*>(&height), sizeof(height));
		
		
		for (const auto &entry : entries)
		{
			uint32_t skip = entry.first;
			memoryStream.write(reinterpret_cast<const char*>(&skip), sizeof(skip));

			ws::Hue pixel = entry.second;

			uint8_t r = pixel.r, g = pixel.g, b = pixel.b, a = pixel.a;
			memoryStream.write(reinterpret_cast<const char*>(&r), sizeof(r));
			memoryStream.write(reinterpret_cast<const char*>(&g), sizeof(g));
			memoryStream.write(reinterpret_cast<const char*>(&b), sizeof(b));
			memoryStream.write(reinterpret_cast<const char*>(&a), sizeof(a));
		}		

		std::string rawData = memoryStream.str();
		
		if(PIXRUN::debug)
			std::cout << "Raw data size: " << rawData.size() << std::endl;
		
		// compress with LZ4
		int maxCompressedSize = LZ4_compressBound(rawData.size());
		std::vector<char> compressedData(maxCompressedSize);
		int compressedSizeInt = LZ4_compress_default(
			rawData.c_str(), 
			compressedData.data(), 
			rawData.size(), 
			maxCompressedSize
		);
		
		if(PIXRUN::debug)
			std::cout << "Compressed size: " << compressedSizeInt << std::endl;
		
		uint64_t compressedSize = static_cast<uint64_t>(compressedSizeInt);
		
		if(compressedSizeInt <= 0) 
		{
			std::cerr << "Compression failed!" << std::endl;
			return false;
		}
		
		outStream.write(reinterpret_cast<const char*>(&versionMajor),sizeof(versionMajor));
		outStream.write(reinterpret_cast<const char*>(&versionMinor),sizeof(versionMinor));
		
		//compression header
		uint64_t origSize = rawData.size();
		outStream.write(reinterpret_cast<const char*>(&origSize), sizeof(origSize));
		if(!outStream)
		{
			std::cerr << "Failed to write origSize" << std::endl;
			return false;
		}
		outStream.write(reinterpret_cast<const char*>(&compressedSize), sizeof(compressedSize));
		if(!outStream)
		{
			std::cerr << "Failed to write compressedSize" << std::endl;
			return false;
		}
		outStream.write(compressedData.data(), static_cast<std::streamsize>(compressedSize));
		if(!outStream)
		{
			std::cerr << "Failed to write compressed data" << std::endl;
			return false;
		}
		
		outStream.flush();
		if(!outStream)
		{
			std::cerr << "Flush failed!" << std::endl;
			return false;
		}
		
		return true;
	}
	inline bool write(ws::Texture &texture,std::string outName)
	{
		std::ofstream file(outName, std::ios::binary);
		if(!file) return false;
		
		bool ok = PIXRUN::write(texture, file);
		file.close();
		
		if(!ok)
		{
			std::remove(outName.c_str());
			return false;
		}
		
		std::ifstream verify(outName, std::ios::binary | std::ios::ate);
		if(!verify)
		{
			std::cerr << "Verification: cannot re-open file" << std::endl;
			return false;
		}
		std::streamsize fileSize = verify.tellg();
		
		verify.seekg(0, std::ios::beg);
		verify.seekg(sizeof(uint16_t) * 2);//skip version major and version minor.
		uint64_t origSize, compressedSize;
		verify.read(reinterpret_cast<char*>(&origSize), sizeof(origSize));
		verify.read(reinterpret_cast<char*>(&compressedSize), sizeof(compressedSize));
		if(!verify)
		{
			std::cerr << "Verification: failed to read header" << std::endl;
			return false;
		}
		
		//bytes = 4(version) + 8(origSize) + 8(compressedSize) + (literal compressed size)
		uint64_t expectedSize = 4 + 8 + 8 + compressedSize;
		if(static_cast<uint64_t>(fileSize) != expectedSize)
		{
			std::cerr << "Verification FAILED: file size " << fileSize
			          << " bytes, expected " << expectedSize << std::endl;
			std::remove(outName.c_str());
			return false;
		}
		
		if(PIXRUN::debug)
			std::cout << "Verification passed: " << outName << " is complete." << std::endl;
		
		return true;
	}
	inline bool write(ws::Texture &texture,std::vector<uint8_t> &outData)
	{
		std::ostringstream oss(std::ios::binary);
		if(PIXRUN::write(texture, oss)) 
		{
			const std::string& data = oss.str();
			std::vector<uint8_t> vec(data.begin(), data.end());
			outData = vec;
			return true;
		}
		return false;
	}
}
#endif