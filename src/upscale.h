// Edge-smoothing pixel-art upscaler (the "hd" filter).
#pragma once
#include <cstdint>

namespace upscale {

constexpr int FACTOR = 4;

// Scales a w*h ARGB picture by FACTOR into dst (w*FACTOR by h*FACTOR).
// Diagonal staircases are turned into smooth anti-aliased edges, while
// straight edges, rectangle corners and single dots stay crisp.
//
// If owner is given (same size as dst), each output pixel also gets the index
// (y*w + x) of the source pixel it belongs to after smoothing: the pixel whose
// colour covers at least half of it. The 2.5D view uses this to give its
// geometry the same smooth outlines.
void scale(const uint32_t* src, int w, int h, uint32_t* dst, int32_t* owner = nullptr);

}
