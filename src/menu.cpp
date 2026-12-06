#include "menu.h"
#include <cstring>
#include "ui.h"
using ui::drawText;
using ui::textWidth;

// The game keeps 0xFF here while its demo loop is running (found by comparing RAM).
static const uint16_t DEMO_FLAG = 0xC001;

struct MenuItem { const char* label; int key; };
// Number keys 1..5 pick the game's starting level.
static const MenuItem ITEMS[] = {
    {"LEVEL 1", 1}, {"LEVEL 5", 2}, {"LEVEL 9", 3}, {"LEVEL 13", 4}, {"PRO", 5},
};
static const int N_ITEMS = 5;

bool StartMenu::inDemo(const MSX& msx) { return msx.ramData()[DEMO_FLAG] == 0xFF; }

// ---------------------------------------------------------------- logic

void StartMenu::reset() {
    dismissed = false;
    wasDemo = true;
    pressKey = -1;
    pressFrames = 0;
}

void StartMenu::frame(MSX& msx) {
    if (pressFrames > 0 && --pressFrames == 0) {
        msx.setKey(0, pressKey, false);
        pressKey = -1;
    }
    if (pressKey >= 0 && pressFrames > 0) msx.setKey(0, pressKey, true);

    bool demo = msx.ramData()[DEMO_FLAG] == 0xFF;
    if (demo && !wasDemo) dismissed = false;   // back in the demo loop (game over)
    wasDemo = demo;
    visible = enabled && demo && !dismissed && pressKey < 0;
}

void StartMenu::choose(int idx) {
    sel = idx;
    pressKey = ITEMS[idx].key;   // MSX keyboard row 0, bit n = digit n
    pressFrames = 6;
    dismissed = true;
    visible = false;
}

bool StartMenu::action(Action a) {
    if (!visible) return false;
    switch (a) {
    case UP: sel = (sel + N_ITEMS - 1) % N_ITEMS; break;
    case DOWN: sel = (sel + 1) % N_ITEMS; break;
    case CONFIRM: choose(sel); break;
    case CANCEL: dismissed = true; visible = false; break;
    }
    return true;
}

bool StartMenu::digit(int n) {
    if (!visible || n < 1 || n > N_ITEMS) return false;
    choose(n - 1);
    return true;
}

// ---------------------------------------------------------------- drawing

void StartMenu::render(const uint32_t* src, uint32_t* dst) const {
    std::memcpy(dst, src, sizeof(uint32_t) * VDP::FB_W * VDP::FB_H);
    if (!visible) return;

    const int x0 = 44, x1 = 228, y0 = 24, y1 = 174;
    for (int y = y0; y < y1; y++)
        for (int x = x0; x < x1; x++) {
            uint32_t& p = dst[y * VDP::FB_W + x];
            bool edge = (y == y0 || y == y1 - 1 || x == x0 || x == x1 - 1);
            if (edge) { p = 0xFFB0B0B0; continue; }
            uint32_t r = (p >> 16) & 0xFF, g = (p >> 8) & 0xFF, b = p & 0xFF;
            p = 0xFF000000 | ((r / 5) << 16) | ((g / 5) << 8) | (b / 5 + 16);
        }

    const char* title = "STARTING LEVEL";
    drawText(dst, (x0 + x1) / 2 - textWidth(title, 2) / 2, y0 + 8, title, 2, 0xFFFFFFFF);

    for (int i = 0; i < N_ITEMS; i++) {
        int y = y0 + 34 + i * 18;
        bool on = i == sel;
        uint32_t col = on ? 0xFFFFD040 : 0xFFA0A0A0;
        if (on) drawText(dst, 72, y, ">", 2, col);
        char key[2] = {char('0' + ITEMS[i].key), 0};
        drawText(dst, 92, y + 4, key, 1, 0xFF707070);
        drawText(dst, 104, y, ITEMS[i].label, 2, col);
    }

    const char* h1 = "UP/DOWN + ENTER, OR KEYS 1-5";
    const char* h2 = "ESC: WATCH THE DEMO";
    drawText(dst, (x0 + x1) / 2 - textWidth(h1, 1) / 2, y1 - 22, h1, 1, 0xFFC0C0C0);
    drawText(dst, (x0 + x1) / 2 - textWidth(h2, 1) / 2, y1 - 12, h2, 1, 0xFFC0C0C0);
}
