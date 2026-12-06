#include "menu.h"
#include <cstring>

// The game keeps 0xFF here while its demo loop is running (found by comparing RAM).
static const uint16_t DEMO_FLAG = 0xC001;

struct MenuItem { const char* label; int key; };
// Number keys 1..5 pick the game's starting level.
static const MenuItem ITEMS[] = {
    {"LEVEL 1", 1}, {"LEVEL 5", 2}, {"LEVEL 9", 3}, {"LEVEL 13", 4}, {"PRO", 5},
};
static const int N_ITEMS = 5;

// ---------------------------------------------------------------- tiny 5x7 font

struct Glyph { char c; uint8_t rows[7]; };
static const Glyph FONT[] = {
    {'A', {0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}}, {'B', {0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E}},
    {'C', {0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E}}, {'D', {0x1E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1E}},
    {'E', {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F}}, {'F', {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10}},
    {'G', {0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0F}}, {'H', {0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}},
    {'I', {0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E}}, {'J', {0x07, 0x02, 0x02, 0x02, 0x02, 0x12, 0x0C}},
    {'K', {0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11}}, {'L', {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F}},
    {'M', {0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11}}, {'N', {0x11, 0x11, 0x19, 0x15, 0x13, 0x11, 0x11}},
    {'O', {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}}, {'P', {0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10}},
    {'Q', {0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D}}, {'R', {0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11}},
    {'S', {0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E}}, {'T', {0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04}},
    {'U', {0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}}, {'V', {0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04}},
    {'W', {0x11, 0x11, 0x11, 0x15, 0x15, 0x15, 0x0A}}, {'X', {0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11}},
    {'Y', {0x11, 0x11, 0x0A, 0x04, 0x04, 0x04, 0x04}}, {'Z', {0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F}},
    {'0', {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E}}, {'1', {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E}},
    {'2', {0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F}}, {'3', {0x1F, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0E}},
    {'4', {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02}}, {'5', {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E}},
    {'6', {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E}}, {'7', {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08}},
    {'8', {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E}}, {'9', {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C}},
    {':', {0x00, 0x0C, 0x0C, 0x00, 0x0C, 0x0C, 0x00}}, {'-', {0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00}},
    {'/', {0x01, 0x01, 0x02, 0x04, 0x08, 0x10, 0x10}}, {'>', {0x08, 0x04, 0x02, 0x01, 0x02, 0x04, 0x08}},
    {'.', {0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x0C}}, {'+', {0x00, 0x04, 0x04, 0x1F, 0x04, 0x04, 0x00}},
    {',', {0x00, 0x00, 0x00, 0x00, 0x0C, 0x04, 0x08}},
};

static const uint8_t* glyph(char c) {
    for (const Glyph& g : FONT) if (g.c == c) return g.rows;
    return nullptr;
}

static int textWidth(const char* s, int scale) { return int(std::strlen(s)) * 6 * scale - scale; }

static void drawText(uint32_t* dst, int x, int y, const char* s, int scale, uint32_t color) {
    for (; *s; s++, x += 6 * scale) {
        const uint8_t* g = glyph(*s);
        if (!g) continue;
        for (int r = 0; r < 7; r++)
            for (int c = 0; c < 5; c++) {
                if (!(g[r] & (0x10 >> c))) continue;
                for (int dy = 0; dy < scale; dy++)
                    for (int dx = 0; dx < scale; dx++) {
                        int px = x + c * scale + dx, py = y + r * scale + dy;
                        if (px >= 0 && px < VDP::FB_W && py >= 0 && py < VDP::FB_H) dst[py * VDP::FB_W + px] = color;
                    }
            }
    }
}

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
