// Background depth layer: a distant rock face drawn behind the cave's empty
// (black) space, so the caverns get depth. The rock is generated here from
// noise (no game graphics); the front-end scrolls it slower than the play area
// (parallax) as the hero moves and as screens change.
#pragma once
#include <cstdint>
#include <vector>

namespace background {

constexpr int SIZE = 256;   // tile size in texels (one framebuffer pixel each); it wraps

// A SIZE x SIZE ARGB tile that repeats seamlessly.
void generate(std::vector<uint32_t>& out);

// Where the layer sits: eases towards a target that follows the hero and
// moves a fraction of a screen at every screen change.
struct Parallax {
    float baseX = 0, baseY = 0;   // moved at screen changes
    float x = 0, y = 0;           // current offset in framebuffer pixels
    bool primed = false;
    // Screen change: the hero left through an edge (dx, dy = -1, 0 or 1).
    void screenChange(int dx, int dy);
    // Once per emulated frame.
    void update(bool heroVisible, float heroX, float heroY);
};

}
