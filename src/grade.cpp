#include "grade.h"
#include <algorithm>
#include <cmath>

namespace grade {

const char* const NAMES[MODES] = {"original", "vivid", "warm", "film"};

int fromName(const std::string& name) {
    for (int i = 0; i < MODES; i++)
        if (name == NAMES[i]) return i;
    return ORIGINAL;
}

void palette(int mode, const uint32_t base[16], uint32_t out[16]) {
    for (int i = 0; i < 16; i++) {
        uint32_t c = base[i];
        float r = ((c >> 16) & 0xFF) / 255.0f, g = ((c >> 8) & 0xFF) / 255.0f, b = (c & 0xFF) / 255.0f;
        float luma = 0.299f * r + 0.587f * g + 0.114f * b;
        auto saturate = [&](float k) {
            r = luma + (r - luma) * k;
            g = luma + (g - luma) * k;
            b = luma + (b - luma) * k;
        };
        auto contrast = [&](float k) {
            r = (r - 0.5f) * k + 0.5f;
            g = (g - 0.5f) * k + 0.5f;
            b = (b - 0.5f) * k + 0.5f;
        };
        switch (mode) {
        case VIVID:   // richer colour, a touch more contrast
            saturate(1.30f);
            contrast(1.08f);
            break;
        case WARM:    // lamp-lit cave: warmer, slightly golden highlights
            saturate(1.10f);
            r = r * 1.06f + 0.02f;
            g = g * 1.00f + 0.01f;
            b = b * 0.86f;
            break;
        case FILM:    // softer colour, cool shadows and warm highlights
            saturate(0.80f);
            r += luma * 0.05f - (1.0f - luma) * 0.02f;
            g += luma * 0.02f + (1.0f - luma) * 0.01f;
            b += -luma * 0.04f + (1.0f - luma) * 0.05f;
            contrast(1.05f);
            break;
        default: break;
        }
        if (luma < 0.01f) r = g = b = 0.0f;   // black stays black
        auto q = [](float v) { return uint32_t(std::clamp(int(v * 255.0f + 0.5f), 0, 255)); };
        out[i] = 0xFF000000u | (q(r) << 16) | (q(g) << 8) | q(b);
    }
}

void vignette(int size, float strength, std::vector<uint32_t>& out) {
    out.resize(size_t(size) * size);
    for (int y = 0; y < size; y++)
        for (int x = 0; x < size; x++) {
            float dx = (x + 0.5f) / size * 2.0f - 1.0f, dy = (y + 0.5f) / size * 2.0f - 1.0f;
            float d = std::sqrt(dx * dx + dy * dy) / std::sqrt(2.0f);      // 0 centre .. 1 corner
            float t = std::clamp((d - 0.35f) / 0.65f, 0.0f, 1.0f);
            float v = 1.0f - strength * t * t * (3.0f - 2.0f * t);         // smoothstep falloff
            uint32_t q = uint32_t(std::clamp(int(v * 255.0f + 0.5f), 0, 255));
            out[size_t(y) * size + x] = 0xFF000000u | (q << 16) | (q << 8) | q;
        }
}

}  // namespace grade
