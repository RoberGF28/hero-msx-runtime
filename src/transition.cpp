#include "transition.h"
#include "vdp.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace {
// Play area in framebuffer pixels (the status bar starts at row 142).
constexpr int PLAY_X0 = VDP::BORDER_X, PLAY_X1 = VDP::FB_W - VDP::BORDER_X;
constexpr int PLAY_Y0 = VDP::BORDER_Y, PLAY_Y1 = 142;

// Hero centre positions that count as "at an edge" / "came in at the far edge".
constexpr float EDGE_BOTTOM = 118, EDGE_TOP = 34, EDGE_LEFT = 24, EDGE_RIGHT = 248;
constexpr float ENTER_TOP = 40, ENTER_BOTTOM = 110, ENTER_LEFT = 40, ENTER_RIGHT = 232;

// A redraw starts with small changes; a dynamite flash changes ~30% at once.
constexpr double REDRAW_MIN = 1.0, REDRAW_MAX = 15.0;   // percent of the play area per frame
constexpr int HIDE_WITHIN = 7;      // frames for the hero to vanish once frozen
constexpr int GIVE_UP = 60;         // frames before abandoning a freeze
constexpr int SLIDE_FRAMES = 6;     // a tenth of a second: quick enough to keep up with the hero

float easeOut(float x) { return 1.0f - (1.0f - x) * (1.0f - x) * (1.0f - x); }
}

void ScreenTransition::cancel() {
    state = IDLE;
    frames = 0;
    heroHid = false;
}

void ScreenTransition::observe(const uint32_t* fb, const fx::Hero& hero) {
    const size_t n = size_t(VDP::FB_W) * VDP::FB_H;
    double change = 0;
    if (prevFb.size() == n) {
        int changed = 0, total = 0;
        for (int y = PLAY_Y0; y < PLAY_Y1; y++)
            for (int x = PLAY_X0; x < PLAY_X1; x++, total++) changed += fb[y * VDP::FB_W + x] != prevFb[y * VDP::FB_W + x];
        change = 100.0 * changed / total;
    }
    prevFb.assign(fb, fb + n);
    if (!enabled) { cancel(); lastHero = hero; return; }

    switch (state) {
    case IDLE:
        if (change >= REDRAW_MIN && change < REDRAW_MAX && lastHero.visible) {
            const fx::Hero& h = lastHero;
            bool edge = true;
            if (h.y >= EDGE_BOTTOM) dir = DOWN;
            else if (h.y <= EDGE_TOP) dir = UP;
            else if (h.x <= EDGE_LEFT) dir = LEFT;
            else if (h.x >= EDGE_RIGHT) dir = RIGHT;
            else edge = false;
            if (edge && oldFactor) {
                state = FROZEN;
                frames = 0;
                heroHid = !hero.visible;
            }
        }
        break;
    case FROZEN:
        frames++;
        if (!hero.visible) {
            // The room is redrawn by the time the picture settles; the game then draws
            // the hero coming in from the edge (partly off screen, so not found yet).
            // Slide right away instead of waiting for the hero to be fully visible.
            if (heroHid && change < REDRAW_MIN) { state = SLIDING; t = 0; }
            heroHid = true;
        } else if (heroHid) {
            bool entered = (dir == DOWN && hero.y <= ENTER_TOP) || (dir == UP && hero.y >= ENTER_BOTTOM) ||
                           (dir == LEFT && hero.x >= ENTER_RIGHT) || (dir == RIGHT && hero.x <= ENTER_LEFT);
            if (entered) { state = SLIDING; t = 0; }
            else cancel();   // reappeared somewhere else: a respawn, not a new screen
        }
        if (state == FROZEN && ((!heroHid && frames > HIDE_WITHIN) || frames > GIVE_UP)) cancel();
        break;
    case SLIDING:
        t += 1.0f / SLIDE_FRAMES;
        if (t >= 1.0f) cancel();
        break;
    }
    if (hero.visible || state == IDLE) lastHero = hero;
}

void ScreenTransition::composite(uint32_t* img, const uint32_t* old, int f, float progress) const {
    const int w = VDP::FB_W * f;
    const int x0 = PLAY_X0 * f, x1 = PLAY_X1 * f, y0 = PLAY_Y0 * f, y1 = PLAY_Y1 * f;
    const int pw = x1 - x0, ph = y1 - y0;
    float e = easeOut(progress);
    if (dir == DOWN || dir == UP) {
        int off = int(e * ph + 0.5f);
        std::vector<uint32_t> fresh(size_t(pw) * ph);
        for (int r = 0; r < ph; r++) std::memcpy(&fresh[size_t(r) * pw], img + size_t(y0 + r) * w + x0, size_t(pw) * 4);
        for (int r = 0; r < ph; r++) {
            int p = dir == DOWN ? r + off : r - off;   // DOWN: old moves up, new comes from below
            const uint32_t* src;
            if (dir == DOWN) src = p < ph ? old + size_t(y0 + p) * w + x0 : &fresh[size_t(p - ph) * pw];
            else src = p >= 0 ? old + size_t(y0 + p) * w + x0 : &fresh[size_t(p + ph) * pw];
            std::memcpy(img + size_t(y0 + r) * w + x0, src, size_t(pw) * 4);
        }
    } else {
        int off = int(e * pw + 0.5f);
        std::vector<uint32_t> row(pw);
        for (int r = y0; r < y1; r++) {
            uint32_t* line = img + size_t(r) * w + x0;
            const uint32_t* oldLine = old + size_t(r) * w + x0;
            std::memcpy(row.data(), line, size_t(pw) * 4);
            for (int c = 0; c < pw; c++) {
                int p = dir == RIGHT ? c + off : c - off;   // RIGHT: old moves left, new comes from the right
                if (dir == RIGHT) line[c] = p < pw ? oldLine[p] : row[p - pw];
                else line[c] = p >= 0 ? oldLine[p] : row[p + pw];
            }
        }
    }
}

void ScreenTransition::process(uint32_t* img, int factor, uint32_t* mul, uint32_t* add) {
    const size_t n = size_t(VDP::FB_W) * VDP::FB_H * factor * factor;
    const size_t m = size_t(VDP::FB_W) * VDP::FB_H;
    if (state != IDLE && (factor != oldFactor || bool(mul) != oldHasMaps)) cancel();   // display mode changed

    if (state == IDLE) {
        oldImg.assign(img, img + n);
        oldFactor = factor;
        oldHasMaps = mul && add;
        if (oldHasMaps) { oldMul.assign(mul, mul + m); oldAdd.assign(add, add + m); }
    } else if (state == FROZEN) {
        std::memcpy(img, oldImg.data(), n * 4);
        if (oldHasMaps) { std::memcpy(mul, oldMul.data(), m * 4); std::memcpy(add, oldAdd.data(), m * 4); }
    } else {
        composite(img, oldImg.data(), factor, t);
        if (oldHasMaps) {
            composite(mul, oldMul.data(), 1, t);
            composite(add, oldAdd.data(), 1, t);
        }
    }
}
