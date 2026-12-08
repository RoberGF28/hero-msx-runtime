// 2.5D view.
//
// 1. Height map. Every framebuffer pixel becomes a column:
//      - backdrop / black cave background: flat, at depth 0
//      - scenery tiles: raised; the height follows how solid the surroundings
//        are (7x7 window), so big rock masses stand tall, thin plants and
//        ragged rock edges stay low, and wall edges get a natural bevel
//      - sprites (hero, enemies): a floating slab in front of the background
//      - status bar: a low, flat panel
// 2. Lighting. Front faces get a cast shadow when something taller lies
//    between them and a light at the upper left; side faces are shaded by the
//    direction they face and darken towards their base.
// 3. Projection. An oblique camera: a column's front face is shifted by
//    height * (kx, ky). Each output pixel marches from the tallest possible
//    height down to the background and takes the first column it meets.
#include "view25d.h"
#include "vdp.h"
#include <algorithm>
#include <cmath>
#include <thread>
#include <vector>

namespace view25d {

const CameraPreset CAMERAS[CAMERA_PRESETS] = {
    {"above-left", 0.15f, 0.30f},
    {"above", 0.0f, 0.34f},
    {"above-right", -0.15f, 0.30f},
    {"low", 0.08f, 0.14f},
    {"steep", 0.22f, 0.50f},
};

namespace {

struct Cell {
    float top, bot;   // the column spans bot..top (towards the viewer)
    uint32_t color;
    float lit;        // front-face brightness, shadow included
};

inline uint32_t shade(uint32_t c, float f) {
    int r = int(((c >> 16) & 0xFF) * f + 0.5f);
    int g = int(((c >> 8) & 0xFF) * f + 0.5f);
    int b = int((c & 0xFF) * f + 0.5f);
    r = r > 255 ? 255 : r;
    g = g > 255 ? 255 : g;
    b = b > 255 ? 255 : b;
    return 0xFF000000u | uint32_t(r << 16) | uint32_t(g << 8) | uint32_t(b);
}

// Face brightness by the direction the ray entered the column from.
constexpr float FACE_TOP = 0.85f, FACE_BOTTOM = 0.45f, FACE_LEFT = 0.72f, FACE_RIGHT = 0.50f;
constexpr float SHADOW = 0.55f;
// Light direction: per unit of height towards the light, move this far in x and y.
constexpr float LIGHT_X = -0.55f, LIGHT_Y = -0.75f;

constexpr float AO_STRENGTH = 0.45f;
constexpr int BLOCK = 4;
constexpr int BIAS = 64;   // keeps coordinates positive so int() can replace floor()

std::vector<Cell> cells;
std::vector<int> solidSum;      // summed-area table of solid scenery pixels
std::vector<float> blockMax;    // tallest column per BLOCK x BLOCK area

}  // namespace

void render(const uint32_t* fb, const uint8_t* layer, const uint8_t* colorIndex, int w, int h,
            uint32_t* out, const Params& p, const uint32_t* smoothColor, const int32_t* owner) {
    const int n = w * h;
    cells.resize(n);
    solidSum.assign(size_t(w + 1) * (h + 1), 0);

    auto solid = [&](int i) { return layer[i] == VDP::LAYER_TILE && colorIndex[i] > 1; };
    for (int y = 0; y < h; y++) {
        int rowSum = 0;
        for (int x = 0; x < w; x++) {
            rowSum += solid(y * w + x);
            solidSum[(y + 1) * (w + 1) + x + 1] = solidSum[y * (w + 1) + x + 1] + rowSum;
        }
    }
    auto density = [&](int x, int y) {
        const int R = 3;
        int x0 = std::max(0, x - R), y0 = std::max(0, y - R);
        int x1 = std::min(w, x + R + 1), y1 = std::min(h, y + R + 1);
        int s = solidSum[y1 * (w + 1) + x1] - solidSum[y0 * (w + 1) + x1] - solidSum[y1 * (w + 1) + x0] +
                solidSum[y0 * (w + 1) + x0];
        return float(s) / float((x1 - x0) * (y1 - y0));
    };

    // ---- 1. height map
    float maxTop = 0;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            int i = y * w + x;
            Cell& c = cells[i];
            c.color = fb[i];
            c.lit = 1.0f;
            c.top = c.bot = 0;
            bool play = y >= VDP::BORDER_Y && y < p.hudFromRow && x >= VDP::BORDER_X && x < w - VDP::BORDER_X;
            if (layer[i] == VDP::LAYER_SPRITE) {
                c.top = p.spriteFront;
                c.bot = std::max(0.0f, p.spriteFront - p.spriteDepth);
            } else if (solid(i)) {
                if (y >= p.hudFromRow) {
                    c.top = p.hudHeight;
                } else {
                    float t = std::clamp((density(x, y) - 0.30f) / 0.40f, 0.0f, 1.0f);
                    c.top = p.decoHeight + (p.wallHeight - p.decoHeight) * t;
                }
            } else if (play && colorIndex[i] <= 1) {
                c.color = p.backWall;
            }
            // Ambient occlusion: low surfaces next to tall rock get darker.
            if (play && c.top < p.wallHeight && layer[i] != VDP::LAYER_SPRITE)
                c.lit = 1.0f - AO_STRENGTH * density(x, y) * (1.0f - c.top / p.wallHeight);
            maxTop = std::max(maxTop, c.top);
        }

    // Highest column top in each BLOCK x BLOCK area, so rays can skip empty height.
    const int bw = (w + BLOCK - 1) / BLOCK, bh = (h + BLOCK - 1) / BLOCK;
    blockMax.assign(size_t(bw) * bh, 0.0f);
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            float& b = blockMax[(y / BLOCK) * bw + x / BLOCK];
            b = std::max(b, cells[y * w + x].top);
        }

    // ---- 2. cast shadows on front faces
    if (p.shadows && maxTop > 0)
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++) {
                Cell& c = cells[y * w + x];
                for (float t = 0.5f; c.top + t <= maxTop; t += 0.5f) {
                    int sx = int(std::floor(x + 0.5f + LIGHT_X * t));
                    int sy = int(std::floor(y + 0.5f + LIGHT_Y * t));
                    if (sx < 0 || sy < 0 || sx >= w || sy >= h) break;
                    const Cell& o = cells[sy * w + sx];
                    float z = c.top + t;
                    if (z <= o.top && z >= o.bot) { c.lit *= SHADOW; break; }
                }
            }

    // ---- 3. project
    const int F = FACTOR, ow = w * F, oh = h * F;
    const float kx = p.kx, ky = p.ky;
    const float m = std::max(std::fabs(kx), std::fabs(ky));
    const float dz = m > 0.01f ? std::min(0.5f, 1.0f / (F * m)) : maxTop + 1.0f;
    const bool rowsFirst = std::fabs(ky) >= std::fabs(kx);
    const bool smooth = smoothColor && owner;
    const int pad = smooth ? 1 : 0;

    auto rows = [&](int yFrom, int yTo) {
        for (int Y = yFrom; Y < yTo; Y++)
            for (int X = 0; X < ow; X++) {
                float u = (X + 0.5f) / F + BIAS, v = (Y + 0.5f) / F + BIAS;
                uint32_t res = 0xFF000000u;
                int prev = -1;

                // Start just above the tallest column this ray can pass through.
                int ax = int(u) - BIAS, bx = int(u - maxTop * kx) - BIAS;
                int ay = int(v) - BIAS, by = int(v - maxTop * ky) - BIAS;
                // With smoothing a sub-pixel can belong to a neighbouring pixel: widen by one.
                int x0 = std::clamp(std::min(ax, bx) - pad, 0, w - 1) / BLOCK, x1 = std::clamp(std::max(ax, bx) + pad, 0, w - 1) / BLOCK;
                int y0 = std::clamp(std::min(ay, by) - pad, 0, h - 1) / BLOCK, y1 = std::clamp(std::max(ay, by) + pad, 0, h - 1) / BLOCK;
                float zTop = 0;
                for (int by2 = y0; by2 <= y1; by2++)
                    for (int bx2 = x0; bx2 <= x1; bx2++) zTop = std::max(zTop, blockMax[by2 * bw + bx2]);
                float z = zTop;

                for (;;) {
                    int ci = -1, hi = 0, cx = 0, cy = 0;
                    if (smooth) {
                        // Which column owns this output-size sub-pixel after smoothing.
                        int hx = int((u - z * kx) * F) - BIAS * F, hy = int((v - z * ky) * F) - BIAS * F;
                        if (hx >= 0 && hy >= 0 && hx < ow && hy < oh) {
                            hi = hy * ow + hx;
                            ci = owner[hi];
                            cx = ci % w;
                            cy = ci / w;
                        }
                    } else {
                        cx = int(u - z * kx) - BIAS;
                        cy = int(v - z * ky) - BIAS;
                        if (cx >= 0 && cy >= 0 && cx < w && cy < h) ci = cy * w + cx;
                    }
                    if (ci >= 0) {
                        const Cell& c = cells[ci];
                        if (z <= c.top && z >= c.bot) {
                            if (prev < 0 || prev == ci || c.top == 0) {   // flat ground has no side faces
                                uint32_t col = c.color;
                                if (smooth && !(c.top == 0 && c.color == p.backWall)) col = smoothColor[hi];
                                res = c.lit == 1.0f ? col : shade(col, c.lit);
                                if (p.clearBack && c.top == 0 && c.color == p.backWall) {
                                    uint32_t a = uint32_t(std::clamp((1.0f - c.lit) * 1.6f, 0.0f, 1.0f) * 255.0f);
                                    res = (res & 0x00FFFFFFu) | (a << 24);
                                }
                            } else {
                                int px = prev % w, py = prev / w;
                                float f;
                                if (py != cy && (px == cx || rowsFirst)) f = cy > py ? FACE_TOP : FACE_BOTTOM;
                                else f = cx > px ? FACE_LEFT : FACE_RIGHT;
                                float span = c.top - c.bot;
                                if (span > 0) f *= 0.65f + 0.35f * (z - c.bot) / span;
                                res = shade(c.color, f);
                            }
                            break;
                        }
                        prev = ci;
                    } else {
                        prev = -1;
                    }
                    if (z <= 0) break;
                    z = std::max(0.0f, z - dz);
                }
                out[Y * ow + X] = res;
            }
    };

    int threads = int(std::thread::hardware_concurrency());
    threads = std::clamp(threads, 1, 8);
    if (threads == 1) {
        rows(0, oh);
    } else {
        std::vector<std::thread> pool;
        int chunk = (oh + threads - 1) / threads;
        for (int t = 0; t < threads; t++) {
            int a = t * chunk, b = std::min(oh, a + chunk);
            if (a < b) pool.emplace_back(rows, a, b);
        }
        for (auto& th : pool) th.join();
    }
}

}  // namespace view25d
