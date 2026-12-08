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

bool StartMenu::inDemo(const MSX& msx) { return msx.ramData()[DEMO_FLAG] == 0xFF; }

const char* const StartMenu::LEVEL_NAMES[StartMenu::LEVELS] = {"1", "5", "9", "13", "PRO"};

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

