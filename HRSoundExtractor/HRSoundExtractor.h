#pragma once
#include "Reader/Reader.h"
#include <vector>
#include <string>
#include <cstdint>

class HRSoundFile
{
public:
	HRSoundFile(const char* filePath)
		: reader(filePath),
		trackBuff(),
		byteCount(0),
		trackLength(0.0f),
		version(Unknown),
		trackSize(0),
		sampleRate(0),
		error(false)
	{
	}

	std::vector<uint8_t> ExtractTrack();

	bool GetError() const { return error; }
	bool IsOpen() const { return reader.is_open(); }

	enum Version
	{
		Ver1 = 1, // present in some of the files, but doesn't contain contain MPEG data (not supported)
		Ver2 = 2, // the total size of the track is in the footer, sizes of chunks not available
		Ver6 = 6, // each chunk has smaller subchunks which denote their sizes beforehand

		Unknown = -1
	};

private:
	bool ReadHeader();
	bool ReadFooter();

	// only used in version 2
	bool ReadMPEGFrame();
	int GetBitrate(int bitrateIndex);

	Reader reader;
	std::vector<uint8_t> trackBuff;

	int byteCount;

	float trackLength; // track length in seconds
	Version version;
	int trackSize; // track size in bytes
	int sampleRate;

	bool error;

	// header
	static constexpr int HEADER_SIZE = 0x10;
	static constexpr const char MAGIC[] = "PARTITIO";

	// footer
	static constexpr int FOOTER_SIZE = 0x65;
	static constexpr const char PARTOFFS[] = "PARTOFFS";
	static constexpr const char STREAMAB[] = "STREAMAB";
	static constexpr const char HEADER__[] = "HEADER__";
};