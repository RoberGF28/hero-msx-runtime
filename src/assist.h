// Assists (infinite power, lives, dynamite) and a speedrun timer with a time
// per level. Both only read and nudge a few RAM bytes the game keeps:
//   C001 0xFF while the demo loop runs     C031 lives     C032 dynamite
//   C154 level number (0 between games)    C174 power (fills to 103, drains slowly)
#pragma once
#include <cstdint>
#include <map>
#include <string>
#include "msx.h"

namespace assist {

struct Options {
    bool power = false, lives = false, dynamite = false;
    bool any() const { return power || lives || dynamite; }
};

// Call once per emulated frame, after the frame runs.
class Helper {
public:
    void apply(MSX& msx, const Options& o);
    void reset() { primed = false; }

private:
    bool primed = false;
    int power = 0, lives = 0, dynamite = 0, level = 0;
    int sinceDrop = 0;   // frames since power last went down
    int dynPending = 0, dynWait = 0;   // a stick just went: give it back if one shows up on screen
};

// Times each level from the moment it starts (C154 changes) to the start of the next.
class Timer {
public:
    void update(const MSX& msx, bool assisted);   // once per emulated frame
    void taint() { if (running) tainted = true; }  // rewind or a loaded save: no best time this level
    void reset();

    bool running = false;
    int level = 0;
    int levelFrames = 0, totalFrames = 0;
    bool tainted = false;
    // The last finished level, shown for a few seconds.
    int splitLevel = 0, splitFrames = 0, splitDelta = 0, splitShow = 0;
    bool splitBest = false, splitHadBest = false;
    int seenLevel = -1;        // C154 last frame (-1: not seen yet)

    std::map<int, int> best;   // level -> frames
    std::string path;          // where best times are kept
    void load();
    void save() const;
    void clearBest();

    // "1:23.45" from frames (59.922 per second).
    static std::string format(int frames);
};

}
