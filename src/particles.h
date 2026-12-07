// Particles laid over the game picture: explosion sparks and smoke, rock
// debris, enemies breaking apart, laser sparks, and embers rising from red rock.
//
// Particles live in framebuffer coordinates and move once per emulated frame,
// so pausing, rewinding or fast-forwarding the game does the same to them.
// Each one also has a height, so in the 2.5D view it sits at the same depth
// as what it came from.
#pragma once
#include <cstdint>
#include <vector>
#include "events.h"

namespace particles {

enum Kind : uint8_t {
    GLOW,    // light: drawn additively with a soft falloff (sparks, embers, flashes)
    SOLID,   // a fleck of something: opaque square (debris)
    SMOKE,   // soft, translucent puff
};

struct Quad {
    float x, y;        // centre, framebuffer pixels (2.5D shift already applied)
    float size;        // framebuffer pixels
    uint8_t r, g, b, a;
    Kind kind;
};

class System {
public:
    float wallHeight = 6.0f;     // heights used for the 2.5D shift
    float spriteHeight = 4.5f;
    bool embers = true;

    // Effects for one of the watcher's events.
    void spawn(const events::Event& e);
    // Advances everything by one emulated frame and lets red rock give off
    // embers. fb/layer/colorIndex: the VDP picture (VDP::FB_W x VDP::FB_H).
    void step(const uint8_t* layer, const uint8_t* colorIndex);
    void clear() { ps.clear(); }
    bool empty() const { return ps.empty(); }

    // The visible particles. kx/ky: the 2.5D camera (0 for the flat picture).
    void quads(float kx, float ky, std::vector<Quad>& out) const;

    // CPU drawing, for headless screenshots: img is `factor` times the framebuffer size.
    void render(uint32_t* img, int factor, float kx, float ky) const;

private:
    struct Particle {
        float x, y, z;
        float vx, vy;
        float gravity, drag;
        float life, maxLife;
        float size, grow;
        float alpha;
        float flicker;          // 0 = steady
        float wobble;           // sideways sway (embers)
        uint32_t color;         // RGB
        Kind kind;
        bool settles;           // comes to rest on rock
        bool ember;
    };
    std::vector<Particle> ps;
    uint32_t seed = 0x9E3779B9u;

    float rnd();                       // 0..1
    float rnd(float a, float b) { return a + (b - a) * rnd(); }
    Particle& add(Kind k, float x, float y, float z);
    void sparks(float x, float y, float z, int count, float speedMin, float speedMax, float lift, float gravity,
                float lifeMin, float lifeMax, float sizeMin, float sizeMax, const uint32_t* colors, int ncolors);
    void flash(float x, float y, float z, float size, uint32_t color, float life);
    void smoke(float x, float y, float z, int count, float spread, uint32_t color, float alpha);
    void shatter(const std::vector<events::Pixel>& px, float ox, float oy, float z, int maxPieces, float speedMin,
                 float speedMax, float lift, float lifeMin, float lifeMax);
};

}
