// Watches the running game for moments worth a visual or haptic effect:
// dynamite explosions, walls destroyed, enemies hit and killed, the hero dying,
// the laser striking rock, and screen changes.
//
// Everything is read from what the game itself does (sprite table, VDP
// registers, the picture, one RAM flag), once per emulated frame.
#pragma once
#include <cstdint>
#include <vector>
#include "fx.h"

class MSX;

namespace events {

struct Pixel {
    int16_t x, y;      // framebuffer position
    uint32_t argb;
};

struct Event {
    // EXPLOSION: the dynamite goes off (the game flashes the screen); WALL_DEBRIS:
    // the flash is over, with the rock it removed (may be none).
    enum Type { EXPLOSION, WALL_DEBRIS, ENEMY_HIT, ENEMY_KILL, DEATH, LASER_SPARK, SCREEN_CHANGE };
    Type type = EXPLOSION;
    float x = 0, y = 0;          // centre, in framebuffer pixels
    int dir = 0;                 // LASER_SPARK: -1 beam points left, +1 right
    std::vector<Pixel> pixels;   // WALL_DEBRIS: destroyed rock; ENEMY_KILL: the enemy's last picture

    Event() = default;
    Event(Type t, float x_, float y_) : type(t), x(x_), y(y_) {}
};

class Watcher {
public:
    // Once per emulated frame, after it ran.
    void observe(const MSX& msx, const fx::Hero& hero);
    // Forget the previous frame (after loading a state, rewinding, resetting).
    void reset() { primed = false; }

    std::vector<Event> events;   // this frame's events (cleared by observe)

private:
    struct Enemy { bool visible = false; int x = 0, y = 0, color = 0, armed = -1000; };

    bool primed = false;
    int frame = 0;
    std::vector<uint32_t> prevFb;
    std::vector<uint8_t> prevLayer;
    fx::Hero prevHero;
    uint8_t prevDying = 0;
    int prevBackdrop = 0;

    // Explosion in progress: the picture from just before it, to find the rock it removed.
    bool flashing = false;
    int flashBackdrop = 0, flashStart = 0, calmFrames = 0, lastFlash = -1000;
    float flashX = 0, flashY = 0;
    std::vector<uint8_t> preLayer;
    std::vector<uint32_t> preFb;

    Enemy enemies[2];   // sprite planes 0-1 and 2-3
    int laserSeen = -1000;
};

}
