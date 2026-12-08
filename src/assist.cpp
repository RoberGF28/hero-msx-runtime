#include "assist.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>

namespace assist {

namespace {

const uint16_t DEMO = 0xC001, LIVES = 0xC031, DYNAMITE = 0xC032, LEVEL = 0xC154, POWER = 0xC174;

// A lit dynamite stick is on screen (sprite planes 6-7, patterns 64-71).
bool dynamiteShown(const MSX& msx) {
    uint16_t sat = uint16_t(msx.vdp.s.reg[5] << 7);
    for (int plane = 6; plane <= 7; plane++) {
        int y = msx.vdp.peekVram(uint16_t(sat + plane * 4)), pat = msx.vdp.peekVram(uint16_t(sat + plane * 4 + 2));
        if (y != 0xD0 && (y < 0xC0 || y == 0xFF) && pat >= 64 && pat <= 71) return true;
    }
    return false;
}

}  // namespace

void Helper::apply(MSX& msx, const Options& o) {
    const uint8_t* r = msx.ramData();
    if (r[DEMO] == 0xFF) { primed = false; return; }
    int p = r[POWER], l = r[LIVES], d = r[DYNAMITE], lv = r[LEVEL];
    if (!primed || lv != level) {
        primed = true;
        power = p; lives = l; dynamite = d; level = lv;
        sinceDrop = 0;
        return;
    }
    // Power drains one step every ~50 frames; at the end of a level it counts down
    // every frame for the bonus. Undo only the slow drain, so the count-down still runs.
    if (p + 1 == power) {
        if (o.power && sinceDrop > 20) { msx.pokeRam(POWER, uint8_t(power)); p = power; }
        sinceDrop = 0;
    } else {
        sinceDrop++;
    }
    // A life is taken when the hero comes back after dying.
    if (o.lives && l + 1 == lives) { msx.pokeRam(LIVES, uint8_t(lives)); l = lives; }
    // A stick is used when it is placed, and it shows up on screen a frame or two later;
    // the bonus count at the end of a level takes them away with none on screen, so
    // those are left alone.
    if (d + 1 == dynamite) { dynPending = dynamite; dynWait = 4; }
    if (dynWait > 0) {
        dynWait--;
        if (o.dynamite && d + 1 == dynPending && dynamiteShown(msx)) {
            msx.pokeRam(DYNAMITE, uint8_t(dynPending));
            d = dynPending;
            dynWait = 0;
        }
    }
    power = p; lives = l; dynamite = d;
}

void Timer::reset() {
    running = false;
    level = 0;
    levelFrames = totalFrames = 0;
    tainted = false;
    splitShow = 0;
}

void Timer::update(const MSX& msx, bool assisted) {
    const uint8_t* r = msx.ramData();
    if (splitShow > 0) splitShow--;
    int prevLevel = seenLevel;
    seenLevel = r[DEMO] == 0xFF ? 0 : r[LEVEL];
    if (r[DEMO] == 0xFF) { if (running) reset(); return; }   // back to the demo loop: game over
    int lv = r[LEVEL];
    if (lv == 0) return;
    if (!running) {   // a game has started
        running = true;
        level = lv;
        levelFrames = totalFrames = 0;
        tainted = prevLevel != 0;   // timing from the very start of the game only
    } else if (lv != level) {   // a level is done
        splitLevel = level;
        splitFrames = levelFrames;
        auto it = best.find(level);
        splitHadBest = it != best.end();
        splitDelta = splitHadBest ? levelFrames - it->second : 0;
        splitBest = !tainted && (!splitHadBest || levelFrames < it->second);
        if (splitBest) { best[level] = levelFrames; save(); }
        splitShow = 5 * 60;
        level = lv;
        levelFrames = 0;
        tainted = false;
    }
    if (assisted) tainted = true;
    levelFrames++;
    totalFrames++;
}

void Timer::load() {
    best.clear();
    std::ifstream f(path);
    std::string line;
    while (std::getline(f, line)) {
        int lv = 0, fr = 0;
        if (std::sscanf(line.c_str(), "level_%d = %d", &lv, &fr) == 2 && lv > 0 && fr > 0) best[lv] = fr;
    }
}

void Timer::save() const {
    if (path.empty()) return;
    std::ofstream f(path);
    f << "# H.E.R.O. best time per level, in frames (59.922 per second)\n";
    for (const auto& b : best) f << "level_" << b.first << " = " << b.second << "   # " << format(b.second) << "\n";
}

void Timer::clearBest() {
    best.clear();
    std::remove(path.c_str());
}

std::string Timer::format(int frames) {
    long cs = long(frames * 100.0 / 59.922 + 0.5);   // hundredths
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%ld:%02ld.%02ld", cs / 6000, (cs / 100) % 60, cs % 100);
    return buf;
}

}  // namespace assist
