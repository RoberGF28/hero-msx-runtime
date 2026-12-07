// Widescreen side fill: a heavily blurred, slowly following copy of the live
// picture, meant to be stretched behind it so the bars at the sides of a 16:9
// screen glow with the colours of the cave instead of staying black.
#pragma once
#include <cstdint>

namespace ambient {

constexpr int W = 68, H = 52;   // the framebuffer shrunk 4x

class Glow {
public:
    // picture: VDP::FB_W x VDP::FB_H ARGB. snap: jump straight to it (no easing),
    // e.g. after loading a state.
    void update(const uint32_t* picture, bool snap = false);
    const uint32_t* image() const { return out; }   // W x H ARGB, opaque

private:
    float acc[W * H * 3] = {};
    uint32_t out[W * H] = {};
    bool primed = false;
};

}
