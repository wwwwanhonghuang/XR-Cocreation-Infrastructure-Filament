#pragma once

#include <math/vec3.h>
#include <vector>
#include <string>
#include <fstream>
#include <stdexcept>
#include <cstdint>
#include <cstring>

struct PointCloudFrame {
    double                                  timestamp;
    std::vector<filament::math::float3>     points;
};

class PointCloudReader {
public:
    explicit PointCloudReader(const std::string& filepath) {
        mFile.open(filepath, std::ios::binary);
        if (!mFile.is_open())
            throw std::runtime_error("Cannot open: " + filepath);

        // Validate magic
        char magic[4];
        mFile.read(magic, 4);
        if (std::memcmp(magic, "PCD3", 4) != 0)
            throw std::runtime_error("Invalid file format");

        // Read total frame count
        mFile.read(reinterpret_cast<char*>(&mTotalFrames), sizeof(uint32_t));
        printf("PointCloudReader: opened file with %u frames\n", mTotalFrames);
    }

    // Returns false when no more frames
    bool readNextFrame(PointCloudFrame& frame) {
        if (mFile.peek() == EOF) return false;

        // Read point count
        int32_t pointCount = 0;
        if (!mFile.read(reinterpret_cast<char*>(&pointCount), sizeof(int32_t)))
            return false;

        // Read timestamp
        if (!mFile.read(reinterpret_cast<char*>(&frame.timestamp), sizeof(double)))
            return false;

        // Read XYZ data
        frame.points.resize(pointCount);
        if (!mFile.read(
                reinterpret_cast<char*>(frame.points.data()),
                pointCount * sizeof(filament::math::float3)))
            return false;

        mCurrentFrame++;
        return true;
    }

    // Load ALL frames at once into memory
    std::vector<PointCloudFrame> readAll() {
        std::vector<PointCloudFrame> frames;
        frames.reserve(mTotalFrames);
        PointCloudFrame frame;
        while (readNextFrame(frame))
            frames.push_back(std::move(frame));
        return frames;
    }

    uint32_t totalFrames()   const { return mTotalFrames; }
    uint32_t currentFrame()  const { return mCurrentFrame; }
    bool     isEOF()         const { return mFile.peek() == EOF; }

private:
    std::ifstream mFile;
    uint32_t      mTotalFrames  = 0;
    uint32_t      mCurrentFrame = 0;
};