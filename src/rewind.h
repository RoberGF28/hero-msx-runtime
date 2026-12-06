// Rewind: a ring buffer of machine snapshots, one per emulated frame.
#pragma once
#include <cstdint>
#include <vector>
#include "msx.h"

class Rewind {
public:
    void setCapacity(int frames);   // e.g. 10 s * 60 = 600 (about 50 MB)
    void push(const MSX& msx);       // after each emulated frame
    bool pop(MSX& msx);              // step back one frame; false when nothing is left
    void clear() { count = 0; }
    int frames() const { return count; }

private:
    std::vector<std::vector<uint8_t>> ring;
    int head = 0;    // next slot to write
    int count = 0;   // snapshots stored
};
