#pragma once
#include <fstream>
#include <ios>
#include <cstdint>

class Reader
{
public:
	Reader(const char* filePath)
		: file(filePath, std::ios::binary)
	{
	}

	template <typename T>
	T Read()
	{
		T val;
		file.read((char*)&val, sizeof(T));

		return val;
	}

	void ReadBytes(char* out, int size)
	{
		file.read(out, size);
	}

	template <typename T>
	T ReadBE()
	{
		T val = Read<T>();

		if (sizeof(T) == 4)
		{
			T temp = val;

			uint8_t* valPtr = (uint8_t*)&val;
			uint8_t* tempPtr = (uint8_t*)&temp;
			
			valPtr[0] = tempPtr[3];
			valPtr[1] = tempPtr[2];
			valPtr[2] = tempPtr[1];
			valPtr[3] = tempPtr[0];
		}
		else if (sizeof(T) == 2)
		{
			T temp = val;

			uint8_t* valPtr = (uint8_t*)&val;
			uint8_t* tempPtr = (uint8_t*)&temp;

			valPtr[0] = tempPtr[1];
			valPtr[1] = tempPtr[0];
		}

		return val;
	}

	bool is_open() const
	{
		return file.is_open();
	}

	auto Tell()
	{
		return file.tellg();
	}

	void Seek(std::streampos pos)
	{
		file.seekg(pos);
	}

	void Seek(std::streamoff off, std::ios_base::seekdir way)
	{
		file.seekg(off, way);
	}

private:
	std::ifstream file;
};