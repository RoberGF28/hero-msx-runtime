#include "background.h"
#include <algorithm>
#include <cmath>

namespace background {

namespace {

// Periodic value noise: the lattice wraps every `period` cells, so the tile repeats.
float lattice(int x, int y, int period, uint32_t seed) {
    x = ((x % period) + period) % period;
    y = ((y % period) + period) % period;
    uint32_t h = uint32_t(x) * 374761393u + uint32_t(y) * 668265263u + seed * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    h ^= h >> 16;
    return float(h & 0xFFFF) / 65535.0f;
}

float noise(float x, float y, int period, uint32_t seed) {
    int ix = int(std::floor(x)), iy = int(std::floor(y));
    float fx = x - float(ix), fy = y - float(iy);
    fx = fx * fx * (3 - 2 * fx);
    fy = fy * fy * (3 - 2 * fy);
    float a = lattice(ix, iy, period, seed), b = lattice(ix + 1, iy, period, seed);
    float c = lattice(ix, iy + 1, period, seed), d = lattice(ix + 1, iy + 1, period, seed);
    return (a + (b - a) * fx) + ((c + (d - c) * fx) - (a + (b - a) * fx)) * fy;
}

// Fractal noise over the tile (u, v in 0..1), every octave periodic.
float fbm(float u, float v, int baseCells, int octaves, uint32_t seed) {
    float sum = 0, amp = 0.5f, norm = 0;
    int cells = baseCells;
    for (int o = 0; o < octaves; o++) {
        sum += amp * noise(u * cells, v * cells, cells, seed + uint32_t(o) * 101u);
        norm += amp;
        amp *= 0.5f;
        cells *= 2;
    }
    return sum / norm;
}

}  // namespace

void generate(std::vector<uint32_t>& out) {
    out.resize(size_t(SIZE) * SIZE);
    for (int y = 0; y < SIZE; y++)
        for (int x = 0; x < SIZE; x++) {
            float u = (x + 0.5f) / SIZE, v = (y + 0.5f) / SIZE;
            float body = fbm(u, v, 4, 5, 7);                       // broad rock masses
            float ridge = 1.0f - std::fabs(2.0f * fbm(u, v, 6, 4, 31) - 1.0f);   // ridges and cracks
            // Strata: wavy horizontal layers, bent by the rock masses (8 layers, so it wraps).
            float strata = 0.5f + 0.5f * std::sin((v * 8.0f + body * 1.6f) * 6.2831853f);
            float rock = 0.55f * body + 0.30f * ridge * ridge + 0.15f * strata;
            float crack = std::clamp((ridge - 0.90f) / 0.10f, 0.0f, 1.0f);   // thin dark seams
            float hollow = std::clamp((0.40f - body) / 0.20f, 0.0f, 1.0f);   // deep pockets
            float lum = std::clamp(rock * (1.0f - 0.7f * crack) * (1.0f - 0.5f * hollow), 0.0f, 1.0f);
            // Dark, dusty brown, cooler in the pockets: far away and out of the light.
            float r = 16 + lum * 84 - hollow * 4, g = 14 + lum * 68 - hollow * 2, b = 18 + lum * 56 + hollow * 8;
            auto q = [](float c) { return uint32_t(std::clamp(int(c + 0.5f), 0, 255)); };
            out[size_t(y) * SIZE + x] = 0xFF000000u | (q(r) << 16) | (q(g) << 8) | q(b);
        }
}

void Parallax::screenChange(int dx, int dy) {
    // The far layer moves about a third of a screen while the play area moves a whole one.
    baseX += float(dx) * 256.0f * 0.33f;
    baseY += float(dy) * 134.0f * 0.33f;
}

void Parallax::update(bool heroVisible, float heroX, float heroY) {
    float tx = baseX, ty = baseY;
    if (heroVisible) {
        tx += (heroX - 136.0f) * 0.12f;   // within a screen it drifts a little with the hero
        ty += (heroY - 75.0f) * 0.12f;
    }
    if (!primed) { x = tx; y = ty; primed = true; }
    x += (tx - x) * 0.12f;
    y += (ty - y) * 0.12f;
}

}  // namespace background
