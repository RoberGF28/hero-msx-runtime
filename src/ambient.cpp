#include "ambient.h"
#include "vdp.h"
#include <algorithm>

namespace ambient {

namespace {
constexpr int R = 3;            // box blur radius, in shrunk pixels; run twice (close to a gaussian)
constexpr float EASE = 0.25f;   // share of the new picture taken each frame: flicker and flashes soften

// Box blur of one channel plane along rows (dx=1) or columns, clamping at the edges.
void boxBlur(const float* src, float* dst, bool rows) {
    const int n = rows ? W : H, lines = rows ? H : W;
    for (int l = 0; l < lines; l++) {
        auto at = [&](int i) { i = std::clamp(i, 0, n - 1); return rows ? l * W + i : i * W + l; };
        float sum = 0;
        for (int i = -R; i <= R; i++) sum += src[at(i)];
        for (int i = 0; i < n; i++) {
            dst[at(i)] = sum / (2 * R + 1);
            sum += src[at(i + R + 1)] - src[at(i - R)];
        }
    }
}
}

void Glow::update(const uint32_t* picture, bool snap) {
    // Shrink 4x by averaging (the framebuffer is exactly 4 * W by 4 * H).
    static_assert(VDP::FB_W == W * 4 && VDP::FB_H == H * 4, "ambient size follows the framebuffer");
    float plane[3][W * H], tmp[W * H];
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            int r = 0, g = 0, b = 0;
            for (int dy = 0; dy < 4; dy++)
                for (int dx = 0; dx < 4; dx++) {
                    uint32_t p = picture[(y * 4 + dy) * VDP::FB_W + x * 4 + dx];
                    r += (p >> 16) & 255;
                    g += (p >> 8) & 255;
                    b += p & 255;
                }
            plane[0][y * W + x] = r / 16.0f;
            plane[1][y * W + x] = g / 16.0f;
            plane[2][y * W + x] = b / 16.0f;
        }
    for (float* c : plane)
        for (int pass = 0; pass < 2; pass++) {
            boxBlur(c, tmp, true);
            boxBlur(tmp, c, false);
        }

    float k = snap || !primed ? 1.0f : EASE;
    primed = true;
    for (int i = 0; i < W * H; i++) {
        for (int c = 0; c < 3; c++) acc[i * 3 + c] += (plane[c][i] - acc[i * 3 + c]) * k;
        out[i] = 0xFF000000u | (uint32_t(acc[i * 3]) << 16) | (uint32_t(acc[i * 3 + 1]) << 8) | uint32_t(acc[i * 3 + 2]);
    }
}

}
