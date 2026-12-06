// Runtime "starting level" menu drawn over the game's demo loop.
// It only presses the game's own number keys; it never changes the game.
#pragma once
#include <cstdint>
#include "msx.h"

class StartMenu {
public:
    enum Action { UP, DOWN, CONFIRM, CANCEL };

    bool enabled = true;
    static bool inDemo(const MSX& msx);   // the game's demo loop (not a game in progress)
    bool visible = false;

    void reset();                       // call after machine reset
    void frame(MSX& msx);               // once per emulated frame (before runFrame)
    bool action(Action a);              // returns true if consumed
    bool digit(int n);                  // keys 1..5, returns true if consumed
    // Composite the menu over src into dst (both VDP::FB_W x VDP::FB_H ARGB)
    void render(const uint32_t* src, uint32_t* dst) const;

private:
    int sel = 0;
    int pressKey = -1;      // MSX key being held for the game (row 0 bit)
    int pressFrames = 0;
    bool wasDemo = true;
    bool dismissed = false;
    void choose(int idx);
};
