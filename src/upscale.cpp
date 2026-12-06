// Edge-smoothing pixel-art upscaler.
//
// Every source pixel E is looked at one corner at a time. For the corner that
// E shares with its right (F), lower (H) and diagonal (I) neighbours: when F
// and H have the same colour and E differs, E is a step on a staircase edge,
// so part of that corner is painted with F's colour. How much is painted
// depends on the slope the neighbours suggest:
//
//   45 degrees  : the area beyond the line u + v = 1.5
//   shallow 2:1 : beyond u + 2v = 2   (the edge continues to the left)
//   steep 1:2   : beyond 2u + v = 2   (the edge continues upwards)
//   corner      : beyond u + v = 1.75 (rectangle corner or single dot: keep it crisp)
//
// u and v run from 0 to 1 across E, with the corner at (1,1). The other three
// corners are handled by mirroring. Coverage is supersampled, so edges come
// out anti-aliased. When both diagonals of a 2x2 block match (a checkerboard),
// the colour that is rarer in the surrounding 4x4 block is taken to be a thin
// line and is kept connected.
#include "upscale.h"

namespace upscale {

namespace {

enum Shape { NONE = -1, DIAG, SHALLOW, STEEP, CORNER, SHAPES };

constexpr int F = FACTOR;
uint8_t cover[SHAPES][F * F];   // for the bottom-right corner
bool tablesReady = false;

void buildTables() {
    const int SS = 8;   // supersamples per axis
    for (int s = 0; s < SHAPES; s++)
        for (int py = 0; py < F; py++)
            for (int px = 0; px < F; px++) {
                int hit = 0;
                for (int sy = 0; sy < SS; sy++)
                    for (int sx = 0; sx < SS; sx++) {
                        double u = (px + (sx + 0.5) / SS) / F;
                        double v = (py + (sy + 0.5) / SS) / F;
                        bool in = false;
                        switch (s) {
                        case DIAG:    in = u + v > 1.5; break;
                        case SHALLOW: in = u + 2 * v > 2.0; break;
                        case STEEP:   in = 2 * u + v > 2.0; break;
                        case CORNER:  in = u + v > 1.75; break;
                        }
                        hit += in;
                    }
                cover[s][py * F + px] = uint8_t((hit * 255 + SS * SS / 2) / (SS * SS));
            }
    tablesReady = true;
}

inline uint32_t mix(uint32_t a, uint32_t b, unsigned t) {
    if (t == 0) return a;
    if (t >= 255) return b;
    unsigned it = 255 - t;
    uint32_t r = (((a >> 16) & 0xFF) * it + ((b >> 16) & 0xFF) * t + 127) / 255;
    uint32_t g = (((a >> 8) & 0xFF) * it + ((b >> 8) & 0xFF) * t + 127) / 255;
    uint32_t bl = ((a & 0xFF) * it + (b & 0xFF) * t + 127) / 255;
    return 0xFF000000u | (r << 16) | (g << 8) | bl;
}

}  // namespace

void scale(const uint32_t* src, int w, int h, uint32_t* dst, int32_t* owner) {
    if (!tablesReady) buildTables();
    const int dw = w * F;

    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            uint32_t e = src[y * w + x];
            const int32_t self = y * w + x;
            int shape[4];
            uint32_t col[4];
            int32_t colOwner[4];
            bool any = false;

            // Corners: 0 = bottom-right, 1 = bottom-left, 2 = top-right, 3 = top-left.
            for (int c = 0; c < 4; c++) {
                int dx = (c & 1) ? -1 : 1, dy = (c & 2) ? -1 : 1;
                auto px = [&](int i, int j) {
                    int xx = x + i * dx, yy = y + j * dy;
                    xx = xx < 0 ? 0 : xx >= w ? w - 1 : xx;
                    yy = yy < 0 ? 0 : yy >= h ? h - 1 : yy;
                    return src[yy * w + xx];
                };
                shape[c] = NONE;
                uint32_t f = px(1, 0), hh = px(0, 1);
                if (f != hh || f == e) continue;

                if (px(1, 1) == e) {
                    // Checkerboard: smooth only if E's colour is the common one here,
                    // so the rarer colour reads as a connected thin line.
                    int ne = 0, nf = 0;
                    for (int j = -1; j <= 2; j++)
                        for (int i = -1; i <= 2; i++) {
                            uint32_t p = px(i, j);
                            ne += p == e;
                            nf += p == f;
                        }
                    if (ne <= nf) continue;
                }

                bool shallow = px(-1, 1) == hh;   // the edge carries on sideways
                bool steep = px(1, -1) == f;      // the edge carries on vertically
                shape[c] = shallow && steep ? CORNER : shallow ? SHALLOW : steep ? STEEP : DIAG;
                col[c] = f;
                int fx = x + dx;
                colOwner[c] = y * w + (fx < 0 ? 0 : fx >= w ? w - 1 : fx);
                any = true;
            }

            const int base = (y * F) * dw + x * F;
            uint32_t* out = dst + base;
            if (!any) {
                for (int py = 0; py < F; py++)
                    for (int qx = 0; qx < F; qx++) out[py * dw + qx] = e;
                if (owner)
                    for (int py = 0; py < F; py++)
                        for (int qx = 0; qx < F; qx++) owner[base + py * dw + qx] = self;
                continue;
            }
            for (int py = 0; py < F; py++)
                for (int qx = 0; qx < F; qx++) {
                    uint32_t p = e;
                    int32_t who = self;
                    for (int c = 0; c < 4; c++) {
                        if (shape[c] == NONE) continue;
                        int tx = (c & 1) ? F - 1 - qx : qx;
                        int ty = (c & 2) ? F - 1 - py : py;
                        uint8_t t = cover[shape[c]][ty * F + tx];
                        p = mix(p, col[c], t);
                        if (t >= 128) who = colOwner[c];
                    }
                    out[py * dw + qx] = p;
                    if (owner) owner[base + py * dw + qx] = who;
                }
        }
}

}  // namespace upscale
