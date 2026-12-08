// Lighting maps at framebuffer resolution.
//   light: red rock emission blurred wide (glow) + the hero lamp (radial falloff)
//   bloom: bright pixels blurred a little
//   mul = min(1, ambient + light)              (never brightens a surface past its colour)
//   add = light * haze + bloom * strength      (coloured haze, visible even on black)
#include "fx.h"
#include "vdp.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace fx {

namespace {

constexpr float RED_R = 1.00f, RED_G = 0.42f, RED_B = 0.15f;      // red rock glow colour
constexpr float LAMP_R = 1.00f, LAMP_G = 0.90f, LAMP_B = 0.70f;   // warm lamp colour

int W = 0, H = 0;
std::vector<float> light, bloom, tmp;   // 3 floats per pixel
std::vector<uint32_t> mul, add;

// Separable box blur, repeated: approximates a Gaussian.
void blur(std::vector<float>& img, int r, int passes) {
    tmp.resize(img.size());
    const float k = 1.0f / float(2 * r + 1);
    for (int p = 0; p < passes; p++) {
        for (int y = 0; y < H; y++) {
            const float* row = &img[size_t(y) * W * 3];
            float* out = &tmp[size_t(y) * W * 3];
            for (int c = 0; c < 3; c++) {
                float sum = 0;
                for (int i = -r; i <= r; i++) sum += row[std::clamp(i, 0, W - 1) * 3 + c];
                for (int x = 0; x < W; x++) {
                    out[x * 3 + c] = sum * k;
                    sum += row[std::min(x + r + 1, W - 1) * 3 + c] - row[std::max(x - r, 0) * 3 + c];
                }
            }
        }
        for (int x = 0; x < W; x++)
            for (int c = 0; c < 3; c++) {
                float sum = 0;
                for (int i = -r; i <= r; i++) sum += tmp[(size_t(std::clamp(i, 0, H - 1)) * W + x) * 3 + c];
                for (int y = 0; y < H; y++) {
                    img[(size_t(y) * W + x) * 3 + c] = sum * k;
                    sum += tmp[(size_t(std::min(y + r + 1, H - 1)) * W + x) * 3 + c] -
                           tmp[(size_t(std::max(y - r, 0)) * W + x) * 3 + c];
                }
            }
    }
}

inline uint32_t pack(float r, float g, float b) {
    auto q = [](float v) { return uint32_t(v >= 1.0f ? 255 : v <= 0.0f ? 0 : int(v * 255.0f + 0.5f)); };
    return 0xFF000000u | (q(r) << 16) | (q(g) << 8) | q(b);
}

}  // namespace

void build(const uint32_t* fb, const uint8_t* layer, const uint8_t* colorIndex, int w, int h, const Hero& hero,
           const Settings& s, const Light* lights, int lightCount) {
    W = w;
    H = h;
    const size_t n = size_t(w) * h;
    light.assign(n * 3, 0.0f);
    bloom.assign(n * 3, 0.0f);

    for (size_t i = 0; i < n; i++) {
        uint8_t ci = colorIndex[i];
        if (layer[i] == VDP::LAYER_TILE && (ci == 6 || ci == 8 || ci == 9)) {   // the reds
            light[i * 3 + 0] = RED_R * s.redGlow;
            light[i * 3 + 1] = RED_G * s.redGlow;
            light[i * 3 + 2] = RED_B * s.redGlow;
        }
        uint32_t c = fb[i];
        float r = ((c >> 16) & 0xFF) / 255.0f, g = ((c >> 8) & 0xFF) / 255.0f, b = (c & 0xFF) / 255.0f;
        float luma = 0.299f * r + 0.587f * g + 0.114f * b;
        if (luma > 0.70f) {
            float t = (luma - 0.70f) / 0.30f;
            bloom[i * 3 + 0] = r * t;
            bloom[i * 3 + 1] = g * t;
            bloom[i * 3 + 2] = b * t;
        }
    }
    blur(light, 4, 3);
    blur(bloom, 1, 2);

    // Radial lights: the hero lamp, then whatever the front-end adds.
    auto radial = [&](float cx, float cy, float radius, float lr, float lg, float lb, float strength) {
        if (radius <= 0 || strength <= 0) return;
        int r = int(radius) + 1;
        for (int y = std::max(0, int(cy) - r); y < std::min(h, int(cy) + r); y++)
            for (int x = std::max(0, int(cx) - r); x < std::min(w, int(cx) + r); x++) {
                float d = std::sqrt((x - cx) * (x - cx) + (y - cy) * (y - cy)) / radius;
                if (d >= 1.0f) continue;
                float f = (1.0f - d) * (1.0f - d) * strength;
                size_t i = size_t(y) * w + x;
                light[i * 3 + 0] += lr * f;
                light[i * 3 + 1] += lg * f;
                light[i * 3 + 2] += lb * f;
            }
    };
    if (hero.visible) radial(hero.x, hero.y, s.lampRadius, LAMP_R, LAMP_G, LAMP_B, s.lamp);
    for (int k = 0; k < lightCount; k++) {
        const Light& l = lights[k];
        radial(l.x, l.y, l.radius, l.r, l.g, l.b, l.strength);
    }

    mul.resize(n);
    add.resize(n);
    for (size_t i = 0; i < n; i++) {
        const float* L = &light[i * 3];
        const float* B = &bloom[i * 3];
        mul[i] = pack(s.ambient + L[0], s.ambient + L[1], s.ambient + L[2]);
        add[i] = pack(L[0] * s.haze + B[0] * s.bloom, L[1] * s.haze + B[1] * s.bloom, L[2] * s.haze + B[2] * s.bloom);
    }
}

uint32_t* mulMap() { return mul.data(); }
uint32_t* addMap() { return add.data(); }

void apply(uint32_t* img, int factor) {
    if (mul.empty()) return;
    const int ow = W * factor, oh = H * factor;
    for (int Y = 0; Y < oh; Y++) {
        float sy = (Y + 0.5f) / factor - 0.5f;
        int ya = std::clamp(int(std::floor(sy)), 0, H - 1), yb = std::min(ya + 1, H - 1);
        float fy = std::clamp(sy - ya, 0.0f, 1.0f);
        for (int X = 0; X < ow; X++) {
            float sx = (X + 0.5f) / factor - 0.5f;
            int xa = std::clamp(int(std::floor(sx)), 0, W - 1), xb = std::min(xa + 1, W - 1);
            float fx = std::clamp(sx - xa, 0.0f, 1.0f);
            auto bil = [&](const std::vector<uint32_t>& m, int shift) {
                auto ch = [&](int y, int x) { return float((m[size_t(y) * W + x] >> shift) & 0xFF); };
                float a = ch(ya, xa) * (1 - fx) + ch(ya, xb) * fx;
                float b = ch(yb, xa) * (1 - fx) + ch(yb, xb) * fx;
                return a * (1 - fy) + b * fy;
            };
            uint32_t& p = img[size_t(Y) * ow + X];
            uint32_t outc = 0xFF000000u;
            for (int shift = 16; shift >= 0; shift -= 8) {
                float v = float((p >> shift) & 0xFF) * bil(mul, shift) / 255.0f + bil(add, shift);
                outc |= uint32_t(v >= 255.0f ? 255 : int(v)) << shift;
            }
            p = outc;
        }
    }
}

}  // namespace fx
