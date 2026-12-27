/*
* Copyright 2026 ghostyface1337
 
This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2 of the License.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License along with this program. If not, see <https://www.gnu.org/licenses/>.
*/


#include <iostream>
#include <fstream>
#include <ios>
#include <cstdint>
#include <format>
#include <vector>
#include <string>
#include "HRSoundExtractor.h"
#include "Reader/Reader.h"

int main(int argc, char* argv[])
{
    if (argc == 1)
    {
        std::cout << "HRSoundExtractor\nCopyright 2026 ghostyface1337\n" << std::endl;
        std::cout << "Usage: HRSoundExtractor <soundFile>" << std::endl;

        return 0;
    }

    for (int i = 1; i < argc; ++i)
    {
#ifdef _DEBUG
        std::cout << std::format("Processing file {}.", argv[i]) << std::endl;
#endif

        HRSoundFile soundFile(argv[i]);
        if (!soundFile.IsOpen())
        {
            std::cout << std::format("Unable to open file {}.\n", argv[i]) << std::endl;
            continue;
        }

        std::vector<uint8_t> trackBuff = soundFile.ExtractTrack();
        if (soundFile.GetError())
        {
            std::cout << std::format("An error has occured during the extraction of the track from: {}.\n", argv[i]) << std::endl;
            continue;
        }

        std::ofstream outFile(std::string(argv[i]) + ".mp3", std::ios::binary);
        if (!outFile.is_open())
        {
            std::cout << std::format("Cannot output file {}.mp3.\n", argv[i]) << std::endl;
            continue;
        }

        outFile.write((char*)trackBuff.data(), trackBuff.size());
        if (!outFile)
        {
            std::cout << std::format("Unable to save file {}.mp3.\n", argv[i]) << std::endl;
            continue;
        }

        std::cout << std::format("Track {}.mp3 of size {} extracted successfully.\n", argv[i], trackBuff.size()) << std::endl;
    }

    system("pause");

    return 0;
}

std::vector<uint8_t> HRSoundFile::ExtractTrack()
{
    if (!ReadHeader() || !ReadFooter())
    {
        error = true;
        return trackBuff;
    }

    float previousFlt2 = 0.0f;
    while (previousFlt2 != endChunkFlt2 && reader.Tell() - std::streamoff(HEADER_SIZE) < byteCount)
    {
        auto currentPos = reader.Tell();

        int currentPosAlign = currentPos & 0xFFF;
        if (currentPosAlign < 0x800) // these chunks are always alined to 0x800
        {
            reader.Seek(currentPos + std::streamoff(0x800 - currentPosAlign));
        }

        int chunkNum = reader.ReadBE<int>();

#ifdef _DEBUG
        std::cout << std::format("Processing chunk {}", chunkNum) << std::endl;
#endif

        float flt1 = reader.ReadBE<float>();
        float flt2 = reader.ReadBE<float>(); // this is some kind of chunk identification, the first and last values are mentioned in the footer
        reader.ReadBE<int>(); // 0

        if (version == Ver6)
        {
            int subChunkNum = reader.ReadBE<int>(); // always 3, pretty sure this is how many subchunks there are

            std::vector<int> subChunkSizes;
            for (int i = 0; i < subChunkNum; ++i)
                subChunkSizes.push_back(reader.ReadBE<int>());

            for (int i = 0; i < subChunkNum; ++i)
            {
                int subChunkSize = subChunkSizes[i];

                // first subchunk is regular audio data, the rest are surround sound (not sure how to interpret them)
                if (i == 0)
                {
                    size_t trackBuffSize = trackBuff.size();
                    trackBuff.resize(trackBuffSize + subChunkSize);
                    reader.ReadBytes((char*)trackBuff.data() + trackBuffSize, subChunkSize);
                }
                else
                {
                    std::vector<uint8_t> temp;
                    temp.resize(subChunkSize);
                    reader.ReadBytes((char*)temp.data(), subChunkSize);
                }
            }
        }
        else
        {
            while (ReadMPEGFrame())
            {
            }
        }


#ifdef _DEBUG
        std::cout << std::format("Chunk {} ends at: 0x{:X}", chunkNum, std::streamoff(reader.Tell())) << std::endl;
#endif

        previousFlt2 = flt2;
    }

    if (version == Ver2 && trackBuff.size() != trackSize)
    {
        std::cout << std::format("Final track size {} does not match expected track size {}!", trackBuff.size(), trackSize) << std::endl;
        error = true;
    }

    return trackBuff;
}

bool HRSoundFile::ReadHeader()
{
    char magic[sizeof(MAGIC) + 1] = {};
    reader.ReadBytes(magic, sizeof(MAGIC));

    if (strcmp(magic, MAGIC) != 0)
    {
        std::cout << std::format("Header magic does not match expected magic: {}!", MAGIC) << std::endl;
        return false;
    }

    int unkInt = reader.ReadBE<int>(); // Idk

    byteCount = reader.ReadBE<int>();
    
    return true;
}

bool HRSoundFile::ReadFooter()
{
    auto currentPos = reader.Tell();

    reader.Seek(-FOOTER_SIZE, std::ios::end);
    auto nowPos = reader.Tell();

    char partOffs[sizeof(PARTOFFS) + 1] = {};
    reader.ReadBytes(partOffs, sizeof(sizeof(PARTOFFS)));
    if (strcmp(partOffs, PARTOFFS) != 0)
    {
        std::cout << std::format("Footer PARTOFFS magic does not match expected magic: {}!", PARTOFFS) << std::endl;
        return false;
    }

    int unkInt = reader.ReadBE<int>(); // 2
    int unkInt2 = reader.ReadBE<int>(); // 16
    int unkInt3 = reader.ReadBE<int>(); // 1009
    int unkInt4 = reader.ReadBE<int>(); // fileId (hash) of itself or some other audio file
    int unkInt5 = reader.ReadBE<int>(); // 1
    int unkInt6 = reader.ReadBE<int>(); // 0 or 1

    char streamAb[sizeof(STREAMAB) + 1] = {};
    reader.ReadBytes(streamAb, sizeof(sizeof(STREAMAB)));
    if (strcmp(streamAb, STREAMAB) != 0)
    {
        std::cout << std::format("Footer STREAMAB magic does not match expected magic: {}!", STREAMAB) << std::endl;
        return false;
    }

    int unkInt7 = reader.ReadBE<int>(); // 1
    int unkInt8 = reader.ReadBE<int>(); // 12
    endChunkFlt2 = reader.ReadBE<float>();
    float unkFloat = reader.ReadBE<float>(); // float 1
    reader.ReadBE<int>(); // 0

    char header__[sizeof(HEADER__) + 1] = {};
    reader.ReadBytes(header__, sizeof(sizeof(HEADER__)));
    if (strcmp(header__, HEADER__) != 0)
    {
        std::cout << std::format("Footer HEADER__ magic does not match expected magic: {}!", HEADER__) << std::endl;
        return false;
    }

    int unkInt9 = reader.ReadBE<int>(); // 5
    int unkInt10 = reader.ReadBE<int>(); // 25
    version = reader.ReadBE<Version>();

    if (version == Ver2)
        trackSize = reader.ReadBE<int>();
    else
        reader.ReadBE<int>(); // -64 for version 6, not track size

    int unkInt11 = reader.ReadBE<int>(); // seems related to version, but it's not always the same
    sampleRate = reader.ReadBE<int>();
    reader.ReadBE<int>(); // 0
    int unkInt12 = reader.ReadBE<int>(); // 1 or 2
    int8_t unkByte = reader.Read<int8_t>(); // 1 or sometimes 0

    reader.Seek(currentPos); // back to where we were before
    return true;
}

// reference: http://www.mp3-tech.org/programmer/frame_header.html
// http://mpgedit.org/mpgedit/mpeg_format/mpeghdr.htm
bool HRSoundFile::ReadMPEGFrame()
{
    auto preHeaderPos = reader.Tell();

    uint32_t header = reader.ReadBE<uint32_t>();
    bool versionId = (header & 0x80000) >> 19;
    int layer = (header & 0x60000) >> 17;

    if (header < 0xFFF) // first 12 bits not set, invalid frame header
    {
        reader.Seek(preHeaderPos);
        return false;
    }
    else if (versionId == false // only MPEG-1 supported (I've only seen this one in HR PC)
        || layer != 1) // only layer 3 supported
    {
        std::cout << std::format("Invalid MPEG or layer version detected at offset: 0x{:X}!", std::streamoff(preHeaderPos)) << std::endl;
        reader.Seek(preHeaderPos);
        return false;
    }

#ifdef _DEBUG
    std::cout << std::format("Processing frame at: 0x{:X}", std::streamoff(preHeaderPos)) << std::endl;
#endif

    bool protection = (header & 0x10000) >> 16;
    int bitrateIndex = (header & 0xF000) >> 12;

    int bitrate = GetBitrate(bitrateIndex);
    if (bitrate == 0)
    {
        std::cout << std::format("Invalid bitrate detected at offset: 0x{:X}!", std::streamoff(preHeaderPos)) << std::endl;
        return false;
    }

    int padding = (header & 0x200) >> 9;

    // frame size (number of samples in frame) is 144 for layer 3
    int frameLength = 144000 * bitrate / sampleRate + padding;

    //if (!protection) // CRC16 follows header if this is false
    //{
    //    int crc16 = reader.ReadBE<uint16_t>();
    //}

    auto trackBuffSize = trackBuff.size();
    trackBuff.resize(trackBuffSize + frameLength);
    reader.Seek(preHeaderPos); // go back before the frame header
    reader.ReadBytes((char*)trackBuff.data() + trackBuffSize, frameLength);

    return true;
}

int HRSoundFile::GetBitrate(int bitrateIndex)
{
    switch (bitrateIndex)
    {
    case 1:
        return 32;
    case 2:
        return 40;
    case 3:
        return 48;
    case 4:
        return 56;
    case 5:
        return 64;
    case 6:
        return 80;
    case 7:
        return 96;
    case 8:
        return 112;
    case 9:
        return 128;
    case 10:
        return 160;
    case 11:
        return 192;
    case 12:
        return 224;
    case 13:
        return 256;
    case 14:
        return 320;

    default:
        return 0;
    }
}