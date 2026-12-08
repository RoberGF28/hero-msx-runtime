// Colour grading: alternative looks for the 16 TMS9918A colours, and the
// vignette mask (darker towards the corners) laid over the play area.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace grade {

enum Mode { ORIGINAL, VIVID, WARM, FILM, MODES };
extern const char* const NAMES[MODES];   // "original", "vivid", "warm", "film"

int fromName(const std::string& name);   // ORIGINAL when unknown
// The 16 graded colours from the chip's own (ARGB).
void palette(int mode, const uint32_t base[16], uint32_t out[16]);
// A size x size ARGB mask: white in the middle, darker towards the corners
// (meant for multiply blending, stretched over the play area).
void vignette(int size, float strength, std::vector<uint32_t>& out);

}
