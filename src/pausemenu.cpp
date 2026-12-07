#include "pausemenu.h"
#include "ui.h"
#include "vdp.h"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>

namespace {

enum Item { I_RESUME, I_SLOT, I_SAVE, I_LOAD, I_VIEW3D, I_CAMERA, I_FILTER, I_EFFECTS, I_RUMBLE, I_REWIND, I_REVERB, I_VOLUME, I_FULLSCREEN, I_WIDESCREEN, I_RESET, I_QUIT, COUNT };
const char* const LABELS[COUNT] = {"RESUME", "SAVE SLOT", "SAVE GAME", "LOAD GAME", "2.5D VIEW", "CAMERA", "FILTER",
                                   "EFFECTS", "RUMBLE", "REWIND", "REVERB", "VOLUME", "FULLSCREEN", "WIDESCREEN", "RESET GAME", "QUIT"};

std::string upper(const char* s) {
    std::string r = s ? s : "";
    for (char& c : r) c = char(std::toupper(static_cast<unsigned char>(c)));
    return r;
}

int wrap(int v, int n) { return (v % n + n) % n; }

}  // namespace

PauseMenu::Result PauseMenu::input(Key k, PauseOptions& o) {
    if (!open) return NONE;
    if (k == BACK) { open = false; return CLOSE; }
    if (k == UP) { sel = wrap(sel - 1, COUNT); return NONE; }
    if (k == DOWN) { sel = wrap(sel + 1, COUNT); return NONE; }

    int step = k == LEFT ? -1 : 1;   // OK acts like "next value" on option rows
    status.clear();
    switch (sel) {
    case I_RESUME: if (k == OK) { open = false; return CLOSE; } return NONE;
    case I_SLOT: o.slot = wrap(o.slot + step, SLOTS); return CHANGED;
    case I_SAVE: return k == OK ? SAVE : NONE;
    case I_LOAD: return k == OK ? LOAD : NONE;
    case I_VIEW3D: o.view3d = !o.view3d; return CHANGED;
    case I_CAMERA: o.camera = wrap(o.camera + step, o.cameraCount); return CHANGED;
    case I_FILTER: o.filter = wrap(o.filter + step, o.filterCount); return CHANGED;
    case I_EFFECTS: o.effects = !o.effects; return CHANGED;
    case I_RUMBLE: o.rumble = !o.rumble; return CHANGED;
    case I_REWIND: o.rewind = !o.rewind; return CHANGED;
    case I_REVERB: o.reverb = std::clamp(o.reverb + step * 5, 0, 100); return CHANGED;
    case I_VOLUME: o.volume = std::clamp(o.volume + step * 5, 0, 100); return CHANGED;
    case I_FULLSCREEN: o.fullscreen = !o.fullscreen; return CHANGED;
    case I_WIDESCREEN: o.widescreen = wrap(o.widescreen - step, 3); return CHANGED;   // FILL, GLOW, OFF
    case I_RESET: return k == OK ? RESET : NONE;
    case I_QUIT: return k == OK ? QUIT : NONE;
    }
    return NONE;
}

void PauseMenu::render(const uint32_t* game, uint32_t* dst, const PauseOptions& o, const SlotInfo* slots) const {
    std::memcpy(dst, game, sizeof(uint32_t) * VDP::FB_W * VDP::FB_H);
    if (!open) return;

    ui::darken(dst, 0, 0, VDP::FB_W, VDP::FB_H, 3, 0);
    const int x0 = 14, x1 = VDP::FB_W - 14, y0 = 8, y1 = VDP::FB_H - 8;
    ui::darken(dst, x0, y0, x1, y1, 2, 18);
    ui::frame(dst, x0, y0, x1, y1, 0xFFB0B0B0);

    const char* title = "PAUSED";
    ui::drawText(dst, (x0 + x1) / 2 - ui::textWidth(title, 2) / 2, y0 + 6, title, 2, 0xFFFFFFFF);

    const int labelX = x0 + 16, valueX = x0 + 96, rowY = y0 + 27, rowH = 9;
    for (int i = 0; i < COUNT; i++) {
        int y = rowY + i * rowH;
        bool on = i == sel;
        uint32_t col = on ? 0xFFFFD040 : 0xFFB8B8B8;
        if (on) ui::drawText(dst, x0 + 6, y, ">", 1, col);
        ui::drawText(dst, labelX, y, LABELS[i], 1, col);

        std::string v;
        char buf[32];
        switch (i) {
        case I_SLOT: std::snprintf(buf, sizeof(buf), "< %d >", o.slot + 1); v = buf; break;
        case I_VIEW3D: v = o.view3d ? "ON" : "OFF"; break;
        case I_CAMERA: v = upper(o.cameraNames ? o.cameraNames[o.camera] : ""); break;
        case I_FILTER: v = upper(o.filterNames ? o.filterNames[o.filter] : ""); break;
        case I_EFFECTS: v = o.effects ? "ON" : "OFF"; break;
        case I_RUMBLE: v = o.rumble ? "ON" : "OFF"; break;
        case I_REWIND: v = o.rewind ? "ON" : "OFF"; break;
        case I_REVERB: std::snprintf(buf, sizeof(buf), "%d%%", o.reverb); v = buf; break;
        case I_VOLUME: std::snprintf(buf, sizeof(buf), "%d%%", o.volume); v = buf; break;
        case I_FULLSCREEN: v = o.fullscreen ? "ON" : "OFF"; break;
        case I_WIDESCREEN: v = o.widescreen == 2 ? "FILL" : o.widescreen == 1 ? "GLOW" : "OFF"; break;
        default: break;
        }
        if (!v.empty()) ui::drawText(dst, valueX, y, v.c_str(), 1, on ? 0xFFFFFFFF : 0xFF909090);
    }

    // Thumbnail of the selected save slot.
    const int tx = x1 - THUMB_W - 12, ty = rowY + 2;
    const SlotInfo& s = slots[o.slot];
    ui::frame(dst, tx - 1, ty - 1, tx + THUMB_W + 1, ty + THUMB_H + 1, 0xFF707070);
    if (s.used && int(s.thumb.size()) == THUMB_W * THUMB_H) {
        for (int y = 0; y < THUMB_H; y++)
            std::memcpy(dst + (ty + y) * VDP::FB_W + tx, &s.thumb[size_t(y) * THUMB_W], THUMB_W * 4);
    } else {
        ui::fillRect(dst, tx, ty, tx + THUMB_W, ty + THUMB_H, 0xFF101018);
        ui::drawText(dst, tx + THUMB_W / 2 - ui::textWidth("EMPTY", 1) / 2, ty + THUMB_H / 2 - 3, "EMPTY", 1, 0xFF707070);
    }
    char cap[16];
    std::snprintf(cap, sizeof(cap), "SLOT %d", o.slot + 1);
    ui::drawText(dst, tx + THUMB_W / 2 - ui::textWidth(cap, 1) / 2, ty + THUMB_H + 4, cap, 1, 0xFFB8B8B8);

    if (!status.empty())
        ui::drawText(dst, tx + THUMB_W / 2 - ui::textWidth(status.c_str(), 1) / 2, ty + THUMB_H + 16, status.c_str(), 1,
                     0xFF60E080);

    const char* hint = "ARROWS/D-PAD   ENTER/A   ESC/B: BACK";
    ui::drawText(dst, (x0 + x1) / 2 - ui::textWidth(hint, 1) / 2, y1 - 11, hint, 1, 0xFF909090);
}
