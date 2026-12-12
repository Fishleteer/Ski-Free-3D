#ifndef PIXRUN_H
#define PIXRUN_H


#include <istream>
#include <ostream>
#include <fstream>
#include <string>
#include <vector>
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <iostream>
#include <algorithm>
#include <functional>
#include <sstream>

#include "lz4.h"

//V3.0
//Dependency on winsimple and Ark are removed. - No format change, therefore file version stays the same.

//Steps> 
//std::vector<char> decomp;
//int width=0,height=0;
//
//decompress(stream,decomp,width,height);
//texture.create(width,height);
//decode(decomp,texture.getBITS(),width,height);

//OR

//ark.m_file.seekg();
//PIXRUN::readFromStream(ark.m_file,Surface(texture.getBITS(),texture.getSize().x,texture.getSize().y,[&texture](int w,int h){texture.create(w,h); return texture.getBITS();}));


//Reason for pointer reference to BITS instead of std::vector<uint8_t> 
//is that BITS are direct to texture but vector requires copying to texture again.

//V2.0 - uses full RLE + removal of full transparency 
//V1.0 - removal of transparency but not full RLE.
namespace PIXRUN  
{	
	//surface contains pointers to the texture that will be changed by pixrun.
	//No double copy required because surface is direct reference.
		
	struct Surface
	{
		void* data = nullptr;
		int width = 0;
		int height = 0;
		std::function<void*(int,int)> create = nullptr;
		
		Surface(void* d,int w,int h,std::function<void*(int,int)> recreate) : data(d),width(w),height(h),create(recreate)
		{}
		//convenient typed accessor.
		uint8_t* bytes() const { return static_cast<uint8_t*>(data); }
	};
	
	
	inline float headerVersion = 3.0;
	inline uint16_t versionMajor = 2;
	inline uint16_t versionMinor = 1;
	inline bool debug = false;
	inline uint64_t maxDecompressedSize = 256ull * 1024 * 1024;      // 256 MB default - a tunable memory cap
	inline bool strictVersionCheck = true;
	inline bool ignoreAlpha = true;
	inline bool useRGBA = false;
	
	inline bool decompress(std::istream& in,std::vector<char>& outDecompressed,uint16_t& outWidth,uint16_t& outHeight)
	{
		uint32_t first4;
		in.read(reinterpret_cast<char*>(&first4), 4);
		if(!in) return false;

		uint16_t vmajor = first4 & 0xFFFF;
		uint16_t vminor = first4 >> 16;

		uint64_t origSize, compressedSize;

		if(vmajor == 2 && vminor > 0) 
		{
			// Version > 2.0 (2.1+) — version already consumed, read header directly
			in.read(reinterpret_cast<char*>(&origSize), 8);
			in.read(reinterpret_cast<char*>(&compressedSize), 8);
		} 
		else 
		{
			// V2.0 or lower — no version field
			// first4 is the low 32 bits of origSize. Simply use those 4 bytes for origSize
			origSize = first4;
			uint32_t hi;
			in.read(reinterpret_cast<char*>(&hi), 4);
			origSize |= static_cast<uint64_t>(hi) << 32;
			in.read(reinterpret_cast<char*>(&compressedSize), 8);
		}
		if(!in) return false;
		
		//make sure the allocation below does not create up to 8GB of space.  
		if(origSize < 8 || compressedSize == 0) return false;          // minimum header size
		if(origSize > (uint64_t)INT_MAX) return false;             // LZ4 uses int
		if(compressedSize > (uint64_t)INT_MAX) return false;
		if(origSize > maxDecompressedSize) return false; 		
	
		std::vector<char> compressedData;
		compressedData.resize(compressedSize);
		outDecompressed.resize(origSize);

		in.read(compressedData.data(), compressedSize);

		if(!in) 
		{
			std::cerr << "PIXRUN: Failed to read compressed data, only " << in.gcount() << " bytes read" << std::endl;
			return false;
		}
		
		int decompressedSize = LZ4_decompress_safe(
			compressedData.data(), 
			outDecompressed.data(), 
			static_cast<int>(compressedSize),   
			static_cast<int>(origSize)          
		);
		if(decompressedSize < 0 || static_cast<uint64_t>(decompressedSize) != origSize)
		{
			std::cerr << "PIXRUN: Failed decompress!" << std::endl;
			return false;
		}
		
		if(outDecompressed.size() < 8) return false;
		
		const uint8_t* ptr = reinterpret_cast<const uint8_t*>(outDecompressed.data());
		
		uint32_t entryCount;
		memcpy(&entryCount, ptr, 4); ptr += 4;
		memcpy(&outWidth, ptr, 2); ptr += 2;
		memcpy(&outHeight, ptr, 2); ptr += 2;
		
		if(PIXRUN::debug)
			std::cout << "runsCount=" << entryCount << ", imgWidth=" << outWidth << ", imgHeight=" << outHeight << std::endl;
		
		return true;
	}
	
	inline bool decode(const std::vector<char>& decompressed,void* pixelBuffer,uint16_t imgWidth,uint16_t imgHeight)
	{
		if(!pixelBuffer) return false;
		if(decompressed.size() < 8) return false;
		
		const uint8_t* ptr = reinterpret_cast<const uint8_t*>(decompressed.data());
		const uint8_t* end = ptr + decompressed.size();
		
		uint32_t entryCount;
		memcpy(&entryCount, ptr, 4); ptr += 4;
		
		uint16_t fileWidth, fileHeight;
		memcpy(&fileWidth, ptr, 2); ptr += 2;
		memcpy(&fileHeight, ptr, 2); ptr += 2;
		
		if(fileWidth != imgWidth || fileHeight != imgHeight) return false;
		
		const uint32_t totalPixels = static_cast<uint32_t>(imgWidth) * imgHeight;
		uint32_t* dst = reinterpret_cast<uint32_t*>(pixelBuffer);
		
		uint32_t pixelIndex = 0;
		for (uint32_t i = 0; i < entryCount; ++i)
		{
			if(ptr + 8 > end) return false;
			uint32_t runLength, color;
			memcpy(&runLength, ptr, 4); ptr += 4;
			memcpy(&color,     ptr, 4); ptr += 4;
			
			if(((color >> 24) & 0xffu) == 0u && ignoreAlpha)
			{
				//100% transparent. 
				//This is an intentional design choice
				//make 100% transparent mean that no underlying colors should be replaced. 
				//This allows Flow to store full canvas at a stable size with only changed data placed on that canvas. 
				uint32_t remaining = totalPixels - pixelIndex;
				if(runLength > remaining) runLength = remaining;
				pixelIndex += runLength;
				if(pixelIndex >= totalPixels) break;
				continue;
			}
			
			uint32_t pixelValue;
			if(useRGBA)
				pixelValue = color;
			else
			{
				// stored as R | G<<8 | B<<16 | A<<24, convert to BGRA byte order
				pixelValue = ((color & 0x00FF0000) >> 16) |   // b
								 (color & 0x0000FF00)        |   // g
								 ((color & 0x000000FF) << 16) |   // r
								 (color & 0xFF000000);            // a
			}
			uint32_t remaining = totalPixels - pixelIndex;
			if(runLength > remaining) runLength = remaining;

			std::fill_n(dst + pixelIndex, runLength, pixelValue);
			pixelIndex += runLength;

			if(pixelIndex >= totalPixels) break;
		}
		return true;
	}
	
	inline bool readFromStream(std::istream &in,Surface surface)
	{
		uint16_t w=0,h=0;
		std::vector<char> decomp;
		if (!decompress(in,decomp,w,h)) return false; 
		
		if(!surface.data || (surface.width != w || surface.height != h))
		{
			if(surface.create)
			{
				surface.data = surface.create(w,h);
				surface.width = w;
				surface.height = h;
				if (!surface.data) return false; 
			}
			else
			{
				std::cerr << "PIXRUN: Failed to read from stream because surface was missing a create function." << std::endl;
				return false;
			}
		}
		return decode(decomp,surface.data,surface.width,surface.height);
	}
	
	//Write to stream - used internally by other write functions.
	inline bool write(void* pixelBuffer,uint16_t width,uint16_t height,std::ostream& outStream)
	{
		std::ostringstream memoryStream(std::ios::binary);

		const uint32_t totalPixels = static_cast<uint32_t>(width) * height;
		const uint32_t* src = reinterpret_cast<const uint32_t*>(pixelBuffer);

		uint32_t entryCount = 0;
		memoryStream.write(reinterpret_cast<const char*>(&entryCount), 4);   // placeholder
		memoryStream.write(reinterpret_cast<const char*>(&width),      2);
		memoryStream.write(reinterpret_cast<const char*>(&height),     2);

		for (uint32_t idx = 0; idx < totalPixels; )
		{
			uint32_t pixel = src[idx];
			uint32_t runLength = 1;
			while (idx + runLength < totalPixels && src[idx + runLength] == pixel)
				++runLength;

			memoryStream.write(reinterpret_cast<const char*>(&runLength), 4);
			uint8_t r = (pixel >> 16) & 0xFF, g = (pixel >> 8) & 0xFF,
					b = pixel        & 0xFF, a = (pixel >> 24) & 0xFF;
			memoryStream.write(reinterpret_cast<const char*>(&r), 1);
			memoryStream.write(reinterpret_cast<const char*>(&g), 1);
			memoryStream.write(reinterpret_cast<const char*>(&b), 1);
			memoryStream.write(reinterpret_cast<const char*>(&a), 1);

			++entryCount;
			idx += runLength;
		}

		memoryStream.seekp(0, std::ios::beg);                                 // back to start
		memoryStream.write(reinterpret_cast<const char*>(&entryCount), 4);    // patch count

		std::string rawData = std::move(memoryStream).str();
		
		if(PIXRUN::debug)
			std::cout << "Raw data size: " << rawData.size() << std::endl;
		
		// compress with LZ4
		if(rawData.size() > static_cast<size_t>(INT_MAX)) return false;
		int maxCompressedSize = LZ4_compressBound(static_cast<int>(rawData.size()));
		if(maxCompressedSize <= 0) return false;
		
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
	
	//Write to file
	inline bool write(void* pixelBuffer,uint16_t width,uint16_t height,std::string outName)
	{
		std::ofstream file(outName, std::ios::binary);
		if(!file) return false;
		
		bool ok = PIXRUN::write(pixelBuffer, width, height, file);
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
	
	//Write to byte array
	inline bool write(void* pixelBuffer,uint16_t width,uint16_t height,std::vector<uint8_t> &outData)
	{
		std::ostringstream oss(std::ios::binary);
		if(PIXRUN::write(pixelBuffer, width, height, oss)) 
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