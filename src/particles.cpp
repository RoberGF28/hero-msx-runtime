#include "particles.h"
#include "vdp.h"
#include <algorithm>
#include <cmath>

namespace particles {

namespace {
constexpr int PLAY_X0 = VDP::BORDER_X, PLAY_X1 = VDP::FB_W - VDP::BORDER_X;
constexpr int PLAY_Y0 = VDP::BORDER_Y, PLAY_Y1 = 142;
constexpr size_t MAX_PARTICLES = 1500;
constexpr int MAX_EMBERS = 120;
constexpr float PI = 3.14159265f;

// Colours (RGB).
const uint32_t FIRE[] = {0xFFF2C0, 0xFFC860, 0xFF9030, 0xFF6020};
const uint32_t HOT[] = {0xFFFFF0, 0xFFF0B0, 0xFFD070};
const uint32_t LASER[] = {0xFFF0C0, 0xFF7040, 0xFFB060};
const uint32_t SOUL[] = {0xFFFFFF, 0xA0C8FF, 0xFFE070};
const uint32_t EMBER[] = {0xFF7A30, 0xFFA040, 0xFF5020};

bool solid(const uint8_t* layer, float x, float y) {
    int ix = int(x), iy = int(y);
    if (ix < PLAY_X0 || ix >= PLAY_X1 || iy < PLAY_Y0 || iy >= PLAY_Y1) return false;
    return layer[iy * VDP::FB_W + ix] == VDP::LAYER_TILE;
}
}

float System::rnd() {
    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    return (seed >> 8) * (1.0f / 16777216.0f);
}

System::Particle& System::add(Kind k, float x, float y, float z) {
    if (ps.size() >= MAX_PARTICLES) ps.erase(ps.begin());   // drop the oldest
    Particle p{};
    p.kind = k;
    p.x = x;
    p.y = y;
    p.z = z;
    p.drag = 1.0f;
    p.alpha = 1.0f;
    p.life = p.maxLife = 30;
    p.size = 1;
    p.color = 0xFFFFFF;
    ps.push_back(p);
    return ps.back();
}

void System::sparks(float x, float y, float z, int count, float speedMin, float speedMax, float lift, float gravity,
                    float lifeMin, float lifeMax, float sizeMin, float sizeMax, const uint32_t* colors, int ncolors) {
    for (int i = 0; i < count; i++) {
        float a = rnd(0, 2 * PI), v = rnd(speedMin, speedMax);
        Particle& p = add(GLOW, x + rnd(-1.5f, 1.5f), y + rnd(-1.5f, 1.5f), z);
        p.vx = std::cos(a) * v;
        p.vy = std::sin(a) * v - lift;
        p.gravity = gravity;
        p.drag = 0.965f;
        p.life = p.maxLife = rnd(lifeMin, lifeMax);
        p.size = rnd(sizeMin, sizeMax);
        p.flicker = 0.35f;
        p.color = colors[int(rnd() * ncolors) % ncolors];
    }
}

void System::flash(float x, float y, float z, float size, uint32_t color, float life) {
    Particle& p = add(GLOW, x, y, z);
    p.size = size;
    p.grow = size * 0.04f;
    p.life = p.maxLife = life;
    p.color = color;
}

void System::smoke(float x, float y, float z, int count, float spread, uint32_t color, float alpha) {
    for (int i = 0; i < count; i++) {
        Particle& p = add(SMOKE, x + rnd(-spread, spread), y + rnd(-spread, spread), z);
        p.vx = rnd(-0.6f, 0.6f);
        p.vy = rnd(-0.7f, -0.15f);
        p.drag = 0.96f;
        p.gravity = -0.004f;
        p.size = rnd(4, 7);
        p.grow = rnd(0.15f, 0.3f);
        p.life = p.maxLife = rnd(50, 100);
        p.alpha = alpha;
        p.color = color;
    }
}

void System::shatter(const std::vector<events::Pixel>& px, float ox, float oy, float z, int maxPieces, float speedMin,
                     float speedMax, float lift, float lifeMin, float lifeMax) {
    if (px.empty()) return;
    // Every n-th pixel becomes a piece, so the pieces cover the whole shape.
    int step = std::max(1, int(px.size()) / maxPieces);
    for (size_t i = size_t(rnd() * step); i < px.size(); i += size_t(step)) {
        const events::Pixel& q = px[i];
        uint32_t brightest = std::max({(q.argb >> 16) & 255, (q.argb >> 8) & 255, q.argb & 255});
        if (brightest < 48) continue;   // black outlines would read as holes, not pieces
        float dx = q.x - ox, dy = q.y - oy, d = std::sqrt(dx * dx + dy * dy) + 1.0f;
        float v = rnd(speedMin, speedMax);
        Particle& p = add(SOLID, q.x + 0.5f, q.y + 0.5f, z);
        p.vx = dx / d * v + rnd(-0.5f, 0.5f);
        p.vy = dy / d * v * 0.6f - lift - rnd(0, 1.0f);
        p.gravity = 0.16f;
        p.drag = 0.985f;
        p.life = p.maxLife = rnd(lifeMin, lifeMax);
        p.size = rnd() < 0.25f ? rnd(2.0f, 3.0f) : rnd(0.8f, 1.8f);   // a few big chunks among the grit
        // Shade each piece a little differently so the rubble has form.
        float shade = rnd(0.5f, 1.0f);
        p.color = (uint32_t(((q.argb >> 16) & 255) * shade) << 16) | (uint32_t(((q.argb >> 8) & 255) * shade) << 8) |
                  uint32_t((q.argb & 255) * shade);
        p.settles = true;
    }
}

void System::spawn(const events::Event& e) {
    using events::Event;
    switch (e.type) {
    case Event::EXPLOSION:
        // The game flashes the whole screen white now, which hides most of this:
        // fast sparks that are still flying when the flash ends.
        flash(e.x, e.y, spriteHeight, 46, 0xFFE8B0, 14);
        sparks(e.x, e.y, spriteHeight, 40, 2.0f, 5.0f, 1.0f, 0.08f, 24, 50, 1.2f, 2.6f, FIRE, 4);
        break;
    case Event::WALL_DEBRIS: {
        // The flash is over: a lingering fireball, a second wave of sparks, smoke, and the rubble.
        flash(e.x, e.y - 2, spriteHeight, 30, 0xFF9A40, 26);
        sparks(e.x, e.y, spriteHeight, 30, 0.6f, 2.6f, 0.8f, 0.05f, 25, 60, 1.0f, 2.2f, FIRE, 4);
        smoke(e.x, e.y - 4, spriteHeight, 18, 7, 0x6E6560, 0.6f);
        shatter(e.pixels, e.x, e.y, wallHeight, 130, 1.5f, 4.0f, 1.4f, 50, 90);
        for (int i = 0; i < 10 && !e.pixels.empty(); i++) {   // dust where the rock was
            const events::Pixel& q = e.pixels[size_t(rnd() * e.pixels.size()) % e.pixels.size()];
            smoke(q.x, q.y, wallHeight, 1, 2, 0x9C9488, 0.4f);
        }
        break;
    }
    case Event::ENEMY_HIT:
        sparks(e.x, e.y, spriteHeight, 10, 1.0f, 3.0f, 0.3f, 0.05f, 8, 18, 1.0f, 1.8f, HOT, 3);
        break;
    case Event::ENEMY_KILL: {
        float r = 0, g = 0, b = 0;
        for (const events::Pixel& q : e.pixels) {
            r += (q.argb >> 16) & 255;
            g += (q.argb >> 8) & 255;
            b += q.argb & 255;
        }
        if (!e.pixels.empty()) {
            float n = float(e.pixels.size());
            // A lighter version of the enemy's own colour for the flash.
            uint32_t c = (uint32_t(std::min(255.0f, r / n * 0.5f + 128)) << 16) |
                         (uint32_t(std::min(255.0f, g / n * 0.5f + 128)) << 8) | uint32_t(std::min(255.0f, b / n * 0.5f + 128));
            flash(e.x, e.y, spriteHeight, 22, c, 9);
        }
        shatter(e.pixels, e.x, e.y, spriteHeight, 120, 0.5f, 2.5f, 1.0f, 40, 80);
        sparks(e.x, e.y, spriteHeight, 14, 1.0f, 3.5f, 0.5f, 0.06f, 10, 24, 1.0f, 2.0f, HOT, 3);
        smoke(e.x, e.y, spriteHeight, 4, 4, 0x8A8090, 0.3f);
        break;
    }
    case Event::DEATH:
        flash(e.x, e.y, spriteHeight, 24, 0xD8E8FF, 10);
        ps.back().alpha = 0.6f;   // a pulse, not a white-out: the hero stays visible
        sparks(e.x, e.y, spriteHeight, 36, 1.0f, 4.0f, 0.4f, 0.06f, 20, 50, 1.0f, 2.2f, SOUL, 3);
        break;
    case Event::LASER_SPARK:
        for (int i = 0; i < 3; i++) {
            Particle& p = add(GLOW, e.x, e.y, spriteHeight);
            p.vx = -e.dir * rnd(0.5f, 2.0f);
            p.vy = rnd(-1.5f, 0.5f);
            p.gravity = 0.12f;
            p.drag = 0.96f;
            p.life = p.maxLife = rnd(6, 14);
            p.size = rnd(0.9f, 1.4f);
            p.flicker = 0.3f;
            p.color = LASER[i % 3];
        }
        flash(e.x, e.y, spriteHeight, 6, 0xFF8050, 3);
        break;
    case Event::SCREEN_CHANGE:
        clear();
        break;
    }
}

void System::step(const uint8_t* layer, const uint8_t* colorIndex) {
    for (Particle& p : ps) {
        p.vy += p.gravity;
        p.vx *= p.drag;
        p.vy *= p.drag;
        if (p.ember) p.vx += std::sin(p.wobble += 0.09f) * 0.012f;
        float nx = p.x + p.vx, ny = p.y + p.vy;
        if (p.settles) {
            // Land on rock when falling onto it from above; slide to a stop.
            if (p.vy > 0 && solid(layer, nx, ny) && !solid(layer, p.x, p.y)) {
                ny = std::floor(ny) - 0.01f;
                while (solid(layer, nx, ny) && ny > PLAY_Y0) ny -= 1.0f;
                p.vy = p.vy > 0.8f ? -p.vy * 0.25f : 0.0f;
                p.vx *= 0.55f;
            }
            if (p.vy < 0 && solid(layer, nx, ny) && !solid(layer, p.x, p.y)) { ny = p.y; p.vy = -p.vy * 0.3f; }   // ceiling
            if (solid(layer, nx, ny) && !solid(layer, p.x, p.y)) { nx = p.x; p.vx = -p.vx * 0.3f; }              // wall
        }
        p.x = nx;
        p.y = ny;
        p.size += p.grow;
        p.life -= 1.0f;
        if (p.x < PLAY_X0 - 4 || p.x >= PLAY_X1 + 4 || p.y < PLAY_Y0 - 8 || p.y >= PLAY_Y1) p.life = 0;
    }
    ps.erase(std::remove_if(ps.begin(), ps.end(), [](const Particle& p) { return p.life <= 0; }), ps.end());

    if (!embers) return;
    int count = 0;
    for (const Particle& p : ps) count += p.ember;
    // Red rock with open space above it now and then lets an ember drift up.
    for (int i = 0; i < 48 && count < MAX_EMBERS; i++) {
        int x = PLAY_X0 + int(rnd() * (PLAY_X1 - PLAY_X0)), y = PLAY_Y0 + 1 + int(rnd() * (PLAY_Y1 - PLAY_Y0 - 1));
        size_t k = size_t(y) * VDP::FB_W + x;
        // A solid red surface: this pixel, its neighbours and the one below are red
        // (single red specks in other rock don't count), with open space above.
        auto red = [&](size_t j) {
            uint8_t ci = colorIndex[j];
            return layer[j] == VDP::LAYER_TILE && (ci == 6 || ci == 8 || ci == 9);
        };
        if (!red(k) || !red(k - 1) || !red(k + 1) || !red(k + VDP::FB_W)) continue;
        if (layer[k - VDP::FB_W] == VDP::LAYER_TILE || rnd() > 0.10f) continue;
        Particle& p = add(GLOW, x + 0.5f, y - 0.5f, wallHeight);
        p.vx = rnd(-0.15f, 0.15f);
        p.vy = rnd(-0.35f, -0.12f);
        p.gravity = -0.002f;
        p.drag = 0.995f;
        p.life = p.maxLife = rnd(70, 160);
        p.size = rnd(1.0f, 1.8f);
        p.flicker = 0.45f;
        p.wobble = rnd(0, 2 * PI);
        p.color = EMBER[int(rnd() * 3) % 3];
        p.ember = true;
        count++;
    }
}

void System::quads(float kx, float ky, std::vector<Quad>& out) const {
    out.clear();
    out.reserve(ps.size());
    // A fixed per-particle phase keeps the flicker stable when the game is paused.
    for (size_t i = 0; i < ps.size(); i++) {
        const Particle& p = ps[i];
        float f = std::clamp(p.life / p.maxLife, 0.0f, 1.0f);
        float a;
        switch (p.kind) {
        case GLOW: a = std::pow(f, 0.8f); break;
        case SOLID: a = std::min(1.0f, f * 4.0f); break;
        default: a = f * std::min(1.0f, (1.0f - f) * 6.0f + 0.15f); break;   // smoke fades in, then out
        }
        if (p.flicker > 0) a *= 1.0f - p.flicker * (0.5f + 0.5f * std::sin(p.life * 1.7f + float(i)));
        a *= p.alpha;
        if (p.ember) a *= std::min(1.0f, (p.maxLife - p.life) / 12.0f);   // embers kindle gently
        Quad q;
        q.x = p.x + p.z * kx;
        q.y = p.y + p.z * ky;
        q.size = p.size;
        q.r = uint8_t(p.color >> 16);
        q.g = uint8_t(p.color >> 8);
        q.b = uint8_t(p.color);
        q.a = uint8_t(std::clamp(a, 0.0f, 1.0f) * 255.0f + 0.5f);
        q.kind = p.kind;
        if (q.a) out.push_back(q);
    }
}

void System::render(uint32_t* img, int factor, float kx, float ky) const {
    std::vector<Quad> qs;
    quads(kx, ky, qs);
    const int W = VDP::FB_W * factor, H = VDP::FB_H * factor;
    for (const Quad& q : qs) {
        float a = q.a / 255.0f;
        float cx = q.x * factor, cy = q.y * factor;
        if (q.kind == SOLID) {
            float h = q.size * factor * 0.5f;
            for (int y = std::max(0, int(cy - h)); y < std::min(H, int(cy + h + 0.999f)); y++)
                for (int x = std::max(0, int(cx - h)); x < std::min(W, int(cx + h + 0.999f)); x++) {
                    uint32_t& d = img[size_t(y) * W + x];
                    auto mix = [&](int sh, int c) { return uint32_t(((d >> sh) & 255) * (1 - a) + c * a) << sh; };
                    d = 0xFF000000u | mix(16, q.r) | mix(8, q.g) | mix(0, q.b);
                }
            continue;
        }
        // GLOW and SMOKE: soft discs (same falloff as the front-end's texture).
        float r = q.size * factor * (q.kind == GLOW ? 1.25f : 0.5f);
        for (int y = std::max(0, int(cy - r)); y < std::min(H, int(cy + r + 1)); y++)
            for (int x = std::max(0, int(cx - r)); x < std::min(W, int(cx + r + 1)); x++) {
                float d = std::sqrt((x + 0.5f - cx) * (x + 0.5f - cx) + (y + 0.5f - cy) * (y + 0.5f - cy)) / r;
                if (d >= 1) continue;
                float w = (1 - d) * (1 - d) * a;
                uint32_t& px = img[size_t(y) * W + x];
                auto chan = [&](int sh, int c) {
                    float v = float((px >> sh) & 255);
                    v = q.kind == GLOW ? std::min(255.0f, v + c * w) : v * (1 - w) + c * w;
                    return uint32_t(v) << sh;
                };
                px = 0xFF000000u | chan(16, q.r) | chan(8, q.g) | chan(0, q.b);
            }
    }
}

}
