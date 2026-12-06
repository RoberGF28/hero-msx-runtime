// Edge-smoothing pixel-art upscaler (the "hd" filter).
#pragma once
#include <cstdint>

namespace upscale {

constexpr int FACTOR = 4;

// Scales a w*h ARGB picture by FACTOR into dst (w*FACTOR by h*FACTOR).
// Diagonal staircases are turned into smooth anti-aliased edges, while
// straight edges, rectangle corners and single dots stay crisp.
void scale(const uint32_t* src, int w, int h, uint32_t* dst);

}
