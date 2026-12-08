#include "events.h"
#include "msx.h"
#include "vdp.h"
#include <algorithm>

namespace events {

namespace {
// Play area in framebuffer pixels (the status bar starts at row 142).
constexpr int PLAY_X0 = VDP::BORDER_X, PLAY_X1 = VDP::FB_W - VDP::BORDER_X;
constexpr int PLAY_Y0 = VDP::BORDER_Y, PLAY_Y1 = 142;

// What the game uses each sprite plane for.
constexpr int PLANE_DYNAMITE = 6, PLANE_LASER = 12;
constexpr uint16_t RAM_DYING = 0xC15B;   // 0 while playing, 255 from the fatal touch until the respawn

constexpr int HIT_TO_KILL = 90;          // frames an enemy may take to vanish after being hit
constexpr double MAX_DEBRIS = 0.05;      // more rock than this vanishing at once is not an explosion

struct Sprite { bool visible; int x, y, color; };

Sprite sprite(const MSX& msx, int plane) {
    uint16_t sat = uint16_t(msx.vdp.s.reg[5] << 7);
    uint8_t y = msx.vdp.peekVram(uint16_t(sat + plane * 4));
    uint8_t x = msx.vdp.peekVram(uint16_t(sat + plane * 4 + 1));
    uint8_t c = msx.vdp.peekVram(uint16_t(sat + plane * 4 + 3));
    // Planes after an end marker (0xD0) aren't drawn; parked planes sit at y >= 0xC0.
    for (int p = 0; p < plane; p++)
        if (msx.vdp.peekVram(uint16_t(sat + p * 4)) == 0xD0) return {false, 0, 0, 0};
    bool visible = y < 0xC0;
    return {visible, VDP::BORDER_X + x, VDP::BORDER_Y + y + 1, c & 15};
}
}

void Watcher::observe(const MSX& msx, const fx::Hero& hero) {
    events.clear();
    frame++;
    const VDP& vdp = msx.vdp;
    const size_t n = size_t(VDP::FB_W) * VDP::FB_H;
    const uint8_t dying = msx.ramData()[RAM_DYING];
    const int backdrop = vdp.s.reg[7] & 15;
    Sprite planes[2][2] = {{sprite(msx, 0), sprite(msx, 1)}, {sprite(msx, 2), sprite(msx, 3)}};
    Sprite laser = sprite(msx, PLANE_LASER);

    const bool displayOn = vdp.s.reg[1] & 0x40;   // the game blanks the screen while it sets up
    if (primed && displayOn) {
        // ---- the hero dies
        if (dying && !prevDying) {
            const fx::Hero& h = hero.visible ? hero : prevHero;
            if (h.visible) events.push_back({Event::DEATH, h.x, h.y});
        }

        // ---- dynamite: the whole background flashes
        Sprite dynamite = sprite(msx, PLANE_DYNAMITE);
        if (!flashing && backdrop != prevBackdrop && !dying && dynamite.visible && (hero.visible || prevHero.visible)) {
            flashing = true;
            flashBackdrop = prevBackdrop;
            flashStart = lastFlash = frame;
            calmFrames = 0;
            flashX = dynamite.x + 8.0f;
            flashY = dynamite.y + 8.0f;
            preLayer = prevLayer;
            preFb = prevFb;
            events.push_back({Event::EXPLOSION, flashX, flashY});
        } else if (flashing) {
            calmFrames = backdrop == flashBackdrop ? calmFrames + 1 : 0;
            if (calmFrames >= 4 || frame - flashStart > 60) {   // the flash can pause for 3 frames
                flashing = false;
                // Rock that was there before the blast and is gone now.
                Event e{Event::WALL_DEBRIS, flashX, flashY};
                for (int y = PLAY_Y0; y < PLAY_Y1; y++)
                    for (int x = PLAY_X0; x < PLAY_X1; x++) {
                        size_t i = size_t(y) * VDP::FB_W + x;
                        if (preLayer[i] == VDP::LAYER_TILE && vdp.layer[i] != VDP::LAYER_TILE)
                            e.pixels.push_back({int16_t(x), int16_t(y), preFb[i]});
                    }
                double share = double(e.pixels.size()) / ((PLAY_X1 - PLAY_X0) * (PLAY_Y1 - PLAY_Y0));
                if (share >= MAX_DEBRIS) e.pixels.clear();   // not rock blown apart: keep the blast, drop the debris
                events.push_back(std::move(e));   // sent even without debris: the blast's aftermath
            }
        }

        // ---- the laser striking rock
        if (laser.visible && hero.visible) {
            laserSeen = frame;
            int dir = laser.x + 8 > hero.x ? 1 : -1;
            int tipX = -1, tipY = 0;
            for (int y = std::max(laser.y, PLAY_Y0); y < std::min(laser.y + 16, PLAY_Y1); y++)
                for (int x = std::max(laser.x, PLAY_X0); x < std::min(laser.x + 16, PLAY_X1); x++) {
                    size_t i = size_t(y) * VDP::FB_W + x;
                    if (vdp.layer[i] != VDP::LAYER_SPRITE || vdp.colorIndex[i] != laser.color) continue;
                    if (tipX < 0 || (dir > 0 ? x > tipX : x < tipX)) { tipX = x; tipY = y; }
                }
            if (tipX >= 0) {
                for (int step = 1; step <= 2; step++) {
                    int x = tipX + dir * step;
                    if (x < PLAY_X0 || x >= PLAY_X1) break;
                    if (vdp.layer[size_t(tipY) * VDP::FB_W + x] == VDP::LAYER_TILE) {
                        Event e{Event::LASER_SPARK, float(tipX), float(tipY)};
                        e.dir = dir;
                        events.push_back(e);
                        break;
                    }
                }
            }
        }

        // ---- enemies (planes 0-1 and 2-3): hit = changes colour in place, kill = then vanishes
        bool weapon = frame - laserSeen <= 3 || frame - lastFlash <= 12;
        for (int k = 0; k < 2; k++) {
            const Sprite& s = planes[k][0];
            Enemy& e = enemies[k];
            if (s.visible && e.visible && s.x == e.x && s.y == e.y && s.color != e.color && weapon && !dying) {
                e.armed = frame;
                events.push_back({Event::ENEMY_HIT, s.x + 8.0f, s.y + 8.0f});
            }
            if (!s.visible && e.visible && frame - e.armed <= HIT_TO_KILL && !dying && hero.visible) {
                Event ev{Event::ENEMY_KILL, e.x + 8.0f, e.y + 8.0f};
                for (int y = std::max(e.y, PLAY_Y0); y < std::min(e.y + 16, PLAY_Y1); y++)
                    for (int x = std::max(e.x, PLAY_X0); x < std::min(e.x + 16, PLAY_X1); x++) {
                        size_t i = size_t(y) * VDP::FB_W + x;
                        if (prevLayer[i] == VDP::LAYER_SPRITE) ev.pixels.push_back({int16_t(x), int16_t(y), prevFb[i]});
                    }
                events.push_back(std::move(ev));
                e.armed = -1000;
            }
        }

        // ---- the hero left the screen (the game hides him while it draws the next one)
        if (prevHero.visible && !hero.visible && !dying && !flashing) events.push_back({Event::SCREEN_CHANGE, prevHero.x, prevHero.y});
    } else {
        flashing = false;
        for (Enemy& e : enemies) e.armed = -1000;
    }

    for (int k = 0; k < 2; k++) {
        enemies[k].visible = planes[k][0].visible;
        enemies[k].x = planes[k][0].x;
        enemies[k].y = planes[k][0].y;
        enemies[k].color = planes[k][0].color;
    }
    prevFb.assign(vdp.fb, vdp.fb + n);
    prevLayer.assign(vdp.layer, vdp.layer + n);
    prevHero = hero;
    prevDying = dying;
    prevBackdrop = backdrop;
    primed = true;
}

}
