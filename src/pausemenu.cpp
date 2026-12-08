#include "pausemenu.h"
#include "ui.h"
#include "vdp.h"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>

namespace {

enum Item {
    I_RESUME, I_SLOT, I_SAVE, I_LOAD, I_TO_VIDEO, I_TO_AUDIO, I_TO_GAMEPLAY, I_TO_CONTROLS, I_RESET, I_QUIT,
    I_KEY0, I_KEY1, I_KEY2, I_KEY3, I_KEY4, I_KEY5, I_PAD0, I_PAD1, I_PAD2, I_PAD3, I_RESET_CONTROLS,
    I_START, I_LEVEL, I_CONTINUE, I_DEMO,
    I_VIEW3D, I_CAMERA, I_FILTER, I_WIDESCREEN, I_FULLSCREEN, I_GRADE, I_EFFECTS, I_VIGNETTE, I_BACKGROUND, I_TRANSITIONS, I_SPRITES,
    I_SOUND, I_VOLUME, I_REVERB, I_RUMBLE,
    I_REWIND, I_RUNAHEAD, I_TIMER, I_POWER, I_LIVES, I_DYNAMITE, I_CLEAR_TIMES,
    I_BACK,
};

struct Row { Item item; const char* label; const char* help; };

const Row ROOT_ROWS[] = {
    {I_RESUME, "RESUME", "BACK TO THE GAME"},
    {I_SLOT, "SAVE SLOT", "PICK ONE OF FOUR SLOTS"},
    {I_SAVE, "SAVE GAME", "SAVE TO THE SLOT (F6)"},
    {I_LOAD, "LOAD GAME", "LOAD FROM THE SLOT (F7)"},
    {I_TO_VIDEO, "VIDEO", "PICTURE, 2.5D VIEW AND EFFECTS"},
    {I_TO_AUDIO, "AUDIO", "SOUND AND RUMBLE"},
    {I_TO_GAMEPLAY, "GAMEPLAY", "REWIND, RUN-AHEAD, TIMER, ASSISTS"},
    {I_TO_CONTROLS, "CONTROLS", "KEYS AND GAMEPAD BUTTONS"},
    {I_RESET, "RESET GAME", "RESTART THE MACHINE (F8)"},
    {I_QUIT, "QUIT", "CLOSE THE PROGRAM"},
};
const Row VIDEO_ROWS[] = {
    {I_VIEW3D, "2.5D VIEW", "RELIEF VIEW OF THE CAVE (F5)"},
    {I_CAMERA, "CAMERA", "2.5D VIEWPOINT (F4)"},
    {I_FILTER, "FILTER", "HOW THE PIXELS ARE SCALED (F10)"},
    {I_WIDESCREEN, "WIDESCREEN", "FILL: BIGGER GAME, GLOW: SOFT SIDES"},
    {I_FULLSCREEN, "FULLSCREEN", "ALSO F11 OR ALT+ENTER"},
    {I_GRADE, "COLOUR", "COLOUR LOOK OF THE WHOLE PICTURE"},
    {I_EFFECTS, "EFFECTS", "LIGHT, PARTICLES, SHAKE, REVERB (F3)"},
    {I_VIGNETTE, "VIGNETTE", "DARKER CORNERS (WITH EFFECTS ON)"},
    {I_BACKGROUND, "BACKGROUND", "FAR ROCK BEHIND THE CAVE (EFFECTS ON)"},
    {I_TRANSITIONS, "TRANSITIONS", "SLIDE BETWEEN SCREENS"},
    {I_SPRITES, "SPRITE LIMIT", "ORIGINAL FLICKER (F9)"},
    {I_BACK, "BACK", ""},
};
const Row AUDIO_ROWS[] = {
    {I_SOUND, "SOUND", "CLEAN: NO ALIASING WHINE"},
    {I_VOLUME, "VOLUME", ""},
    {I_REVERB, "REVERB", "CAVE ECHO (WITH EFFECTS ON)"},
    {I_RUMBLE, "RUMBLE", "GAMEPAD RUMBLE"},
    {I_BACK, "BACK", ""},
};
const Row GAMEPLAY_ROWS[] = {
    {I_REWIND, "REWIND", "HOLD BACKSPACE OR LEFT SHOULDER"},
    {I_RUNAHEAD, "RUN-AHEAD", "CONTROLS ANSWER A FRAME SOONER"},
    {I_TIMER, "TIMER", "TIME EACH LEVEL, KEEP THE BEST"},
    {I_POWER, "INF. POWER", "POWER NEVER RUNS OUT"},
    {I_LIVES, "INF. LIVES", "LIVES ARE NOT USED UP"},
    {I_DYNAMITE, "INF. DYNAMITE", "DYNAMITE IS NOT USED UP"},
    {I_CLEAR_TIMES, "CLEAR BEST TIMES", "FORGET ALL BEST LEVEL TIMES"},
    {I_BACK, "BACK", ""},
};

const Row CONTROLS_ROWS[] = {
    {I_KEY0, "KEY UP", "ENTER, THEN PRESS A KEY"},
    {I_KEY1, "KEY DOWN", "ENTER, THEN PRESS A KEY"},
    {I_KEY2, "KEY LEFT", "ENTER, THEN PRESS A KEY"},
    {I_KEY3, "KEY RIGHT", "ENTER, THEN PRESS A KEY"},
    {I_KEY4, "KEY FIRE", "ENTER, THEN PRESS A KEY"},
    {I_KEY5, "KEY REWIND", "ENTER, THEN PRESS A KEY"},
    {I_PAD0, "PAD A", "FIRE, NONE OR AN MSX KEY"},
    {I_PAD1, "PAD B", "FIRE, NONE OR AN MSX KEY"},
    {I_PAD2, "PAD X", "FIRE, NONE OR AN MSX KEY"},
    {I_PAD3, "PAD Y", "FIRE, NONE OR AN MSX KEY"},
    {I_RESET_CONTROLS, "DEFAULTS", "ARROWS, SPACE, BACKSPACE, PAD: FIRE"},
    {I_BACK, "BACK", ""},
};

const Row TITLE_ROWS[] = {
    {I_START, "START GAME", "OR PRESS 1-5 TO START AT A LEVEL"},
    {I_LEVEL, "LEVEL", "WHERE THE GAME STARTS"},
    {I_CONTINUE, "CONTINUE", "LOAD THE NEWEST SAVE"},
    {I_SLOT, "SAVE SLOT", "PICK ONE OF FOUR SLOTS"},
    {I_LOAD, "LOAD GAME", "LOAD FROM THE SLOT"},
    {I_TO_VIDEO, "VIDEO", "PICTURE, 2.5D VIEW AND EFFECTS"},
    {I_TO_AUDIO, "AUDIO", "SOUND AND RUMBLE"},
    {I_TO_GAMEPLAY, "GAMEPLAY", "REWIND, RUN-AHEAD, TIMER, ASSISTS"},
    {I_TO_CONTROLS, "CONTROLS", "KEYS AND GAMEPAD BUTTONS"},
    {I_DEMO, "WATCH DEMO", "ESC ALSO WATCHES THE DEMO"},
    {I_QUIT, "QUIT", "CLOSE THE PROGRAM"},
};

struct PageDef { const char* title; const Row* rows; int count; };
const PageDef PAGE_DEFS[PauseMenu::PAGES] = {
    {"PAUSED", ROOT_ROWS, int(sizeof(ROOT_ROWS) / sizeof(Row))},
    {"VIDEO", VIDEO_ROWS, int(sizeof(VIDEO_ROWS) / sizeof(Row))},
    {"AUDIO", AUDIO_ROWS, int(sizeof(AUDIO_ROWS) / sizeof(Row))},
    {"GAMEPLAY", GAMEPLAY_ROWS, int(sizeof(GAMEPLAY_ROWS) / sizeof(Row))},
    {"CONTROLS", CONTROLS_ROWS, int(sizeof(CONTROLS_ROWS) / sizeof(Row))},
    {"H.E.R.O.", TITLE_ROWS, int(sizeof(TITLE_ROWS) / sizeof(Row))},
};

std::string upper(const char* s) {
    std::string r = s ? s : "";
    for (char& c : r) c = char(std::toupper(static_cast<unsigned char>(c)));
    return r;
}

int wrap(int v, int n) { return n > 0 ? (v % n + n) % n : 0; }

const char* onOff(bool b) { return b ? "ON" : "OFF"; }

std::string valueText(Item it, const PauseOptions& o) {
    char buf[32];
    switch (it) {
    case I_SLOT: std::snprintf(buf, sizeof(buf), "< %d >", o.slot + 1); return buf;
    case I_TO_VIDEO: case I_TO_AUDIO: case I_TO_GAMEPLAY: case I_TO_CONTROLS: return ">";
    case I_LEVEL: return std::string("< ") + (o.levelNames ? o.levelNames[o.startLevel] : "") + " >";
    case I_KEY0: case I_KEY1: case I_KEY2: case I_KEY3: case I_KEY4: case I_KEY5: return upper(o.keyNames[it - I_KEY0].c_str());
    case I_PAD0: case I_PAD1: case I_PAD2: case I_PAD3: return o.padNames ? o.padNames[o.pad[it - I_PAD0]] : "";
    case I_VIEW3D: return onOff(o.view3d);
    case I_CAMERA: return upper(o.cameraNames ? o.cameraNames[o.camera] : "");
    case I_FILTER: return upper(o.filterNames ? o.filterNames[o.filter] : "");
    case I_WIDESCREEN: return o.widescreen == 2 ? "FILL" : o.widescreen == 1 ? "GLOW" : "OFF";
    case I_FULLSCREEN: return onOff(o.fullscreen);
    case I_EFFECTS: return onOff(o.effects);
    case I_GRADE: return upper(o.gradeNames ? o.gradeNames[o.grade] : "");
    case I_VIGNETTE: return onOff(o.vignette);
    case I_BACKGROUND: return onOff(o.background);
    case I_TRANSITIONS: return onOff(o.transitions);
    case I_SPRITES: return onOff(o.spriteLimit);
    case I_VOLUME: std::snprintf(buf, sizeof(buf), "%d%%", o.volume); return buf;
    case I_REVERB: std::snprintf(buf, sizeof(buf), "%d%%", o.reverb); return buf;
    case I_RUMBLE: return onOff(o.rumble);
    case I_SOUND: return o.cleanSound ? "CLEAN" : "ORIGINAL";
    case I_REWIND: return onOff(o.rewind);
    case I_RUNAHEAD: return onOff(o.runAhead);
    case I_TIMER: return onOff(o.timer);
    case I_POWER: return onOff(o.assistPower);
    case I_LIVES: return onOff(o.assistLives);
    case I_DYNAMITE: return onOff(o.assistDynamite);
    default: return "";
    }
}

}  // namespace

PauseMenu::Result PauseMenu::input(Key k, PauseOptions& o) {
    if (!open) return NONE;
    if (capture >= 0) return NONE;   // the front-end is waiting for a key
    const PageDef& pd = PAGE_DEFS[page];
    int& s = sel[page];
    if (k == BACK) {
        status.clear();
        if (page != home) { page = home; return NONE; }
        open = false;
        return home == TITLE ? DEMO : CLOSE;   // on the title, back means watch the demo
    }
    if (k == UP) { s = wrap(s - 1, pd.count); return NONE; }
    if (k == DOWN) { s = wrap(s + 1, pd.count); return NONE; }

    int step = k == LEFT ? -1 : 1;   // OK acts like "next value" on option rows
    status.clear();
    switch (pd.rows[s].item) {
    case I_RESUME: if (k == OK) { open = false; return CLOSE; } return NONE;
    case I_SLOT: o.slot = wrap(o.slot + step, SLOTS); return CHANGED;
    case I_SAVE: return k == OK ? SAVE : NONE;
    case I_LOAD: return k == OK ? LOAD : NONE;
    case I_TO_VIDEO: if (k != LEFT) page = VIDEO; return NONE;
    case I_TO_AUDIO: if (k != LEFT) page = AUDIO; return NONE;
    case I_TO_GAMEPLAY: if (k != LEFT) page = GAMEPLAY; return NONE;
    case I_TO_CONTROLS: if (k != LEFT) page = CONTROLS; return NONE;
    case I_KEY0: case I_KEY1: case I_KEY2: case I_KEY3: case I_KEY4: case I_KEY5:
        if (k == OK) capture = int(pd.rows[s].item - I_KEY0);
        return NONE;
    case I_PAD0: case I_PAD1: case I_PAD2: case I_PAD3: {
        int& p = o.pad[pd.rows[s].item - I_PAD0];
        p = wrap(p + step, o.padCount);
        return CHANGED;
    }
    case I_RESET_CONTROLS: return k == OK ? RESET_CONTROLS : NONE;
    case I_RESET: return k == OK ? RESET : NONE;
    case I_QUIT: return k == OK ? QUIT : NONE;
    case I_BACK: if (k == OK) page = home; return NONE;
    case I_START: return k == OK ? START : NONE;
    case I_LEVEL: o.startLevel = wrap(o.startLevel + step, o.levelCount); return NONE;
    case I_CONTINUE: return k == OK ? CONTINUE : NONE;
    case I_DEMO: if (k == OK) { open = false; return DEMO; } return NONE;
    case I_VIEW3D: o.view3d = !o.view3d; return CHANGED;
    case I_CAMERA: o.camera = wrap(o.camera + step, o.cameraCount); return CHANGED;
    case I_FILTER: o.filter = wrap(o.filter + step, o.filterCount); return CHANGED;
    case I_WIDESCREEN: o.widescreen = wrap(o.widescreen - step, 3); return CHANGED;   // FILL, GLOW, OFF
    case I_FULLSCREEN: o.fullscreen = !o.fullscreen; return CHANGED;
    case I_EFFECTS: o.effects = !o.effects; return CHANGED;
    case I_GRADE: o.grade = wrap(o.grade + step, o.gradeCount); return CHANGED;
    case I_VIGNETTE: o.vignette = !o.vignette; return CHANGED;
    case I_BACKGROUND: o.background = !o.background; return CHANGED;
    case I_TRANSITIONS: o.transitions = !o.transitions; return CHANGED;
    case I_SPRITES: o.spriteLimit = !o.spriteLimit; return CHANGED;
    case I_VOLUME: o.volume = std::clamp(o.volume + step * 5, 0, 100); return CHANGED;
    case I_REVERB: o.reverb = std::clamp(o.reverb + step * 5, 0, 100); return CHANGED;
    case I_RUMBLE: o.rumble = !o.rumble; return CHANGED;
    case I_SOUND: o.cleanSound = !o.cleanSound; return CHANGED;
    case I_REWIND: o.rewind = !o.rewind; return CHANGED;
    case I_RUNAHEAD: o.runAhead = !o.runAhead; return CHANGED;
    case I_TIMER: o.timer = !o.timer; return CHANGED;
    case I_POWER: o.assistPower = !o.assistPower; return CHANGED;
    case I_LIVES: o.assistLives = !o.assistLives; return CHANGED;
    case I_DYNAMITE: o.assistDynamite = !o.assistDynamite; return CHANGED;
    case I_CLEAR_TIMES: return k == OK ? CLEAR_TIMES : NONE;
    }
    return NONE;
}

void PauseMenu::render(const uint32_t* game, uint32_t* dst, const PauseOptions& o, const SlotInfo* slots) const {
    std::memcpy(dst, game, sizeof(uint32_t) * VDP::FB_W * VDP::FB_H);
    if (!open) return;
    if (page == TITLE) { renderTitle(dst, o, slots); return; }

    ui::darken(dst, 0, 0, VDP::FB_W, VDP::FB_H, 3, 0);
    const int x0 = 14, x1 = VDP::FB_W - 14, y0 = 8, y1 = VDP::FB_H - 8;
    ui::darken(dst, x0, y0, x1, y1, 2, 18);
    ui::frame(dst, x0, y0, x1, y1, 0xFFB0B0B0);

    const PageDef& pd = PAGE_DEFS[page];
    ui::drawText(dst, (x0 + x1) / 2 - ui::textWidth(pd.title, 2) / 2, y0 + 6, pd.title, 2, 0xFFFFFFFF);

    const bool root = page == ROOT;
    const int labelX = x0 + 16, valueX = root ? x0 + 96 : x0 + 110, rowY = y0 + 30, rowH = root ? 12 : 11;
    const int s = sel[page];
    for (int i = 0; i < pd.count; i++) {
        int y = rowY + i * rowH;
        bool on = i == s;
        uint32_t col = on ? 0xFFFFD040 : 0xFFB8B8B8;
        if (on) ui::drawText(dst, x0 + 6, y, ">", 1, col);
        ui::drawText(dst, labelX, y, pd.rows[i].label, 1, col);
        std::string v = valueText(pd.rows[i].item, o);
        if (capture >= 0 && pd.rows[i].item == I_KEY0 + capture) v = "PRESS A KEY...";
        if (!v.empty()) ui::drawText(dst, valueX, y, v.c_str(), 1, on ? 0xFFFFFFFF : 0xFF909090);
    }

    if (root) {
        // Thumbnail of the selected save slot.
        const int tx = x1 - THUMB_W - 12, ty = rowY + 2;
        const SlotInfo& si = slots[o.slot];
        ui::frame(dst, tx - 1, ty - 1, tx + THUMB_W + 1, ty + THUMB_H + 1, 0xFF707070);
        if (si.used && int(si.thumb.size()) == THUMB_W * THUMB_H) {
            for (int y = 0; y < THUMB_H; y++)
                std::memcpy(dst + (ty + y) * VDP::FB_W + tx, &si.thumb[size_t(y) * THUMB_W], THUMB_W * 4);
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
    }

    // What the selected row does, then the keys.
    const char* help = capture >= 0 ? "ESC: KEEP THE OLD KEY" : status.empty() || root ? pd.rows[s].help : status.c_str();
    if (help && *help) ui::drawText(dst, (x0 + x1) / 2 - ui::textWidth(help, 1) / 2, y1 - 24, help, 1, 0xFF80C0FF);
    const char* hint = root ? "ARROWS/D-PAD   ENTER/A   ESC/B: BACK" : "LEFT/RIGHT: CHANGE   ESC/B: BACK";
    ui::drawText(dst, (x0 + x1) / 2 - ui::textWidth(hint, 1) / 2, y1 - 11, hint, 1, 0xFF909090);
}

void PauseMenu::renderTitle(uint32_t* dst, const PauseOptions& o, const SlotInfo* slots) const {
    const int W = VDP::FB_W, H = VDP::FB_H;
    ui::darken(dst, 0, 0, W, H, 3, 10);
    ui::darken(dst, 24, 56, W - 24, H - 4, 3, 12);   // calmer still behind the list and the hints
    ui::darken(dst, 0, H - 30, W, H, 4, 0);          // and the hint lines stand clear of the picture

    // The name in the runtime's own font, large, with a warm drop shadow.
    const char* name = "H.E.R.O.";
    const int tw = ui::textWidth(name, 4), tx = W / 2 - tw / 2, ty = 12;
    ui::drawText(dst, tx + 2, ty + 2, name, 4, 0xFF6A1808);
    ui::drawText(dst, tx, ty, name, 4, 0xFFFFC848);
    const char* sub = "MSX RUNTIME";
    ui::drawText(dst, W / 2 - ui::textWidth(sub, 1) / 2, ty + 34, sub, 1, 0xFF9090A0);

    const PageDef& pd = PAGE_DEFS[TITLE];
    const int s = sel[TITLE];
    const int labelX = 44, valueX = 116, rowY = 62, rowH = 10;
    for (int i = 0; i < pd.count; i++) {
        int y = rowY + i * rowH;
        bool on = i == s;
        Item it = pd.rows[i].item;
        bool dim = it == I_CONTINUE && !o.hasSaves;
        uint32_t col = on ? 0xFFFFD040 : dim ? 0xFF686870 : 0xFFC8C8C8;
        if (on) ui::drawText(dst, labelX - 10, y, ">", 1, col);
        ui::drawText(dst, labelX, y, pd.rows[i].label, 1, col);
        std::string v = valueText(it, o);
        if (!v.empty()) ui::drawText(dst, valueX, y, v.c_str(), 1, on ? 0xFFFFFFFF : 0xFF909090);
    }

    // The selected save slot, while a save row is chosen.
    Item cur = pd.rows[s].item;
    if (cur == I_CONTINUE || cur == I_SLOT || cur == I_LOAD) {
        const int px = W - THUMB_W - 22, py = rowY + 8;
        int slot = o.slot;
        const SlotInfo& si = slots[slot];
        ui::frame(dst, px - 1, py - 1, px + THUMB_W + 1, py + THUMB_H + 1, 0xFF707070);
        if (si.used && int(si.thumb.size()) == THUMB_W * THUMB_H) {
            for (int y = 0; y < THUMB_H; y++)
                std::memcpy(dst + (py + y) * W + px, &si.thumb[size_t(y) * THUMB_W], THUMB_W * 4);
        } else {
            ui::fillRect(dst, px, py, px + THUMB_W, py + THUMB_H, 0xFF101018);
            ui::drawText(dst, px + THUMB_W / 2 - ui::textWidth("EMPTY", 1) / 2, py + THUMB_H / 2 - 3, "EMPTY", 1, 0xFF707070);
        }
        char cap[16];
        std::snprintf(cap, sizeof(cap), "SLOT %d", slot + 1);
        ui::drawText(dst, px + THUMB_W / 2 - ui::textWidth(cap, 1) / 2, py + THUMB_H + 4, cap, 1, 0xFFB8B8B8);
    }

    const char* help = status.empty() ? pd.rows[s].help : status.c_str();
    ui::drawText(dst, W / 2 - ui::textWidth(help, 1) / 2, H - 26, help, 1, status.empty() ? 0xFF80C0FF : 0xFF60E080);
    const char* hint = "ARROWS/D-PAD   ENTER/A   ESC/B: DEMO";
    ui::drawText(dst, W / 2 - ui::textWidth(hint, 1) / 2, H - 13, hint, 1, 0xFF909090);
}
