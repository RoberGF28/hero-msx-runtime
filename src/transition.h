// Smooth screen transitions.
//
// H.E.R.O. changes screens by redrawing the play area piece by piece over
// about 17 frames while the hero is hidden, then the hero reappears at the
// opposite edge. This watches for that pattern and:
//   1. freezes the picture on the last clean frame while the game redraws,
//   2. as soon as the redraw settles, slides from that frame to the live new
//      screen in a tenth of a second (the game keeps running),
//   3. gives up and shows the live picture if the pattern doesn't complete
//      (a death or respawn, or something happening near an edge).
// Only the play area moves; the status bar stays still.
#pragma once
#include <cstdint>
#include <vector>
#include "fx.h"

class ScreenTransition {
public:
    enum Dir { DOWN, UP, LEFT, RIGHT };

    bool enabled = true;

    // Once per displayed frame, after emulation: watches the framebuffer and hero.
    void observe(const uint32_t* fb, const fx::Hero& hero);
    void cancel();

    // Once per displayed frame, after the picture is drawn (at `factor` times the
    // framebuffer size, plus optional lighting maps at 1x): remembers it, or
    // replaces it with the frozen or sliding image.
    void process(uint32_t* img, int factor, uint32_t* mul = nullptr, uint32_t* add = nullptr);

    bool active() const { return state != IDLE; }

private:
    enum State { IDLE, FROZEN, SLIDING };
    State state = IDLE;
    Dir dir = DOWN;
    int frames = 0;
    bool heroHid = false;
    float t = 0;

    fx::Hero lastHero;
    std::vector<uint32_t> prevFb;
    std::vector<uint32_t> oldImg, oldMul, oldAdd;
    int oldFactor = 0;
    bool oldHasMaps = false;

    void composite(uint32_t* img, const uint32_t* old, int factor, float progress) const;
};
