#ifndef FISHLETEER_ARK
#define FISHLETEER_ARK

#include <cstdint>
#include <fstream>
#include <iostream>
#include <unordered_map>
#include <filesystem>
#include <algorithm>
#include <cstring> 

namespace fs = std::filesystem;

//Note to self...
//Completely coded without copying from AI without understanding the code. I typed it all out and understood it all.
//So don't ditch this code for safety reasons. It is certainly human made.


class Ark
{
	public:
	
	Ark()
	{}
	~Ark()
	{close();}
	
	
	std::unordered_map<std::string,std::vector<uint8_t>> loadRAMFiles;
	std::unordered_map<std::string,std::string> loadDISKFiles;
	
	
	void addFile(std::string name,std::vector<uint8_t> data)
	{
		loadRAMFiles[name] = data;
	}
	void addFile(std::string name,const std::string path)
	{
		fs::path relative_path(path);
		loadDISKFiles[name] = std::filesystem::absolute(relative_path).string();
	}
	
	bool addFolder(std::string folder)
	{
		int lastSize = loadDISKFiles.size();
		
		fs::path root = fs::absolute(folder);
        if(!fs::exists(root) || !fs::is_directory(root)) 
		{
            std::cerr << "Error: root folder does not exist: " << folder << std::endl;
            return false;
        }		
		for(auto& entry : fs::recursive_directory_iterator(folder))
		{
			if(fs::is_regular_file(entry.path()))
			{
				fs::path full = entry.path();
				fs::path rel = fs::relative(full,folder);
				std::string relPath = rel.generic_string(); // forward slashes
				loadDISKFiles[relPath] = folder + "\\" + relPath;
			}
		}
		
        if(loadDISKFiles.size() == lastSize) 
		{
            std::cerr << "No files found in " << folder << std::endl;
            return false;
        }		
		return true;
	}
	
	bool save(std::string outPath)
	{
		//Save structure:
		//Header
		//All Directories - points to the data afterwards
		//Data.
		
		
		
		std::ofstream out(outPath, std::ios::binary);
		if(!out) return false;
		
		
		uint32_t fileCount = static_cast<uint32_t>(loadRAMFiles.size() + loadDISKFiles.size());
		
		//get the total directory size before writing
		//the number constants are the size of the memory section that the entire directory line will use.
		// 4 - length of filename length variable
		// path.size() length of filename variable
		// 8 - size of absolute offset variable
		// 8 - size of the dataSize variable
		uint64_t dirSize = 0;
		for (const auto& [name, data] : loadRAMFiles) 
			dirSize += 4 + name.size() + 8 + 8;
		for (const auto& [name, path] : loadDISKFiles) 
			dirSize += 4 + name.size() + 8 + 8;
		
		//data starts after the header (magic + version + fileCount) and the directory
		uint64_t dataStart = (sizeof(uint32_t) * 3) + dirSize;
		uint64_t currentOffset = dataStart;

		struct EntryInfo 
		{
			std::string name;
			uint64_t offset;
			uint64_t size;
			bool isRAM;                  // true if from loadRAMFiles
			const std::vector<uint8_t>* ramData; // pointer to vector (only for RAM)
			std::string diskPath;        // path (only for DISK)
		};
		
		std::vector<EntryInfo> entries;
		entries.reserve(fileCount);		

		// process RAM files: get their size and store pointer to data
		for(auto& [name, data] : loadRAMFiles) 
		{
			uint64_t size = static_cast<uint64_t>(data.size());
			entries.push_back({name, currentOffset, size, true, &data, ""});
			currentOffset += size;
		}		
		
		// process DISK files: get file size from disk
		for(auto& [name, path] : loadDISKFiles) 
		{
			std::ifstream in(path, std::ios::binary | std::ios::ate);
			if(!in) 
			{
				std::cerr << "save: cannot open disk file: " << path << std::endl;
				return false;
			}
			uint64_t size = static_cast<uint64_t>(in.tellg());
			in.close();
			entries.push_back({name, currentOffset, size, false, nullptr, path});
			currentOffset += size;
		}	
		
		
		//header
		uint32_t magic = 0x48534946; // "FISH"
		uint32_t version = 1;
		
		out.write(reinterpret_cast<const char*>(&magic),sizeof(magic));
		out.write(reinterpret_cast<const char*>(&version),sizeof(version));
		out.write(reinterpret_cast<const char*>(&fileCount),sizeof(fileCount));
		
		//write directories
		for(const auto& e : entries) 
		{
			uint32_t nameLen = static_cast<uint32_t>(e.name.size());
			out.write(reinterpret_cast<const char*>(&nameLen), sizeof(nameLen));
			out.write(e.name.c_str(), nameLen);
			out.write(reinterpret_cast<const char*>(&e.offset), sizeof(e.offset));
			out.write(reinterpret_cast<const char*>(&e.size), sizeof(e.size));
		}		
		
		
		//Write Data sequentially so that they land in the locations specified by the directory.
		char buffer[65536];//write in 64kb chunks for write efficiency
		for (const auto& e : entries) 
		{
			if(e.isRAM) 
				out.write(reinterpret_cast<const char*>(e.ramData->data()),static_cast<std::streamsize>(e.size));
			else
			{
				std::ifstream in(e.diskPath, std::ios::binary);
				if(!in) 
				{
					std::cerr << "save: cannot open disk file for reading: " << e.diskPath << std::endl;
					return false;
				}
				while(in.read(buffer, sizeof(buffer)) || in.gcount() > 0) 
					out.write(buffer, in.gcount());
				
			}
		}
		out.close();
		return true;
	}
	
	bool open(std::string path)
	{
		close();
		m_file.open(path,std::ios::binary);
		if(!m_file) 
		{
			std::cerr << "open: cannot open file\n";
			return false;
		}		
		
		uint32_t magic,version,fileCount;
		
		//magic
		m_file.read(reinterpret_cast<char*>(&magic),sizeof(magic));
		if(magic != 0x48534946)//"FISH"
		{
			std::cerr << "open: Invalid Magic Number\n";
			return false;
		}

		//version
		m_file.read(reinterpret_cast<char*>(&version), sizeof(version));
		if (version != 1) {
			std::cerr << "Version mismatch\n";
			return false;
		}
		
		//fileCount
		m_file.read(reinterpret_cast<char*>(&fileCount), sizeof(fileCount));
		
		m_entries.clear();
		for(uint32_t a = 0;a<fileCount;a++)
		{
			//name length
			uint32_t nameLen;
			m_file.read(reinterpret_cast<char*>(&nameLen), sizeof(nameLen));
			if(!m_file) 
			{
				std::cerr << "Failed to read nameLength for entry " << a << "\n";
				return false;
			}			
			
			//name
			std::string name(nameLen, '\0');
			m_file.read(&name[0], nameLen);
			if (!m_file) {
				std::cerr << "Failed to read name for entry " << a << "\n";
				return false;
			}
			
			//data offset and size
			uint64_t offset, size;
			m_file.read(reinterpret_cast<char*>(&offset), sizeof(offset));
			m_file.read(reinterpret_cast<char*>(&size), sizeof(size));
			if(!m_file) 
			{
				std::cerr << "Failed to read offset/size for entry " << a << "\n";
				return false;
			}
			m_entries[name] = {offset,size};
		}
		return true;
	}

    void close() 
	{
        if (m_file.is_open()) m_file.close();
        m_entries.clear();
    }

    bool hasFile(std::string name) const 
	{
        return m_entries.find(name) != m_entries.end();
    }	


    std::vector<uint8_t> readFile(std::string name) 
	{
        auto it = m_entries.find(name);
        if(it == m_entries.end()) 
			return {};
        m_file.seekg(it->second.offset);
        std::vector<uint8_t> data(static_cast<size_t>(it->second.size));
        m_file.read(reinterpret_cast<char*>(data.data()), it->second.size);
        return data;
    }	
	


	struct Entry {
		uint64_t offset;
		uint64_t size;
	};
	std::unordered_map<std::string, Entry> m_entries;
	std::ifstream m_file;	
};

#endif