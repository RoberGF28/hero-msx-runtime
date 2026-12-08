// The runtime's menus (keyboard or gamepad), drawn with its own font: the pause
// menu and its pages (video, audio, gameplay, controls), save slots with
// thumbnails, reset and quit.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

struct PauseOptions {
    bool view3d = true;
    int camera = 0;
    const char* const* cameraNames = nullptr;
    int cameraCount = 0;
    int filter = 0;
    const char* const* filterNames = nullptr;
    int filterCount = 0;
    bool effects = true;
    int grade = 0;        // colour look
    const char* const* gradeNames = nullptr;
    int gradeCount = 0;
    bool vignette = true;
    bool background = true;
    bool cleanSound = true;
    bool runAhead = false;
    bool timer = false;   // speedrun timer
    bool assistPower = false, assistLives = false, assistDynamite = false;
    // Controls: keyboard keys for up, down, left, right, fire, rewind (SDL scancodes) and
    // what each gamepad face button does (A, B, X, Y: an index into padNames).
    static const int KEYS = 6, PADS = 4;
    int keys[KEYS] = {};
    std::string keyNames[KEYS];
    int pad[PADS] = {};
    const char* const* padNames = nullptr;
    int padCount = 0;
    bool transitions = true;
    int reverb = 22;      // 0..100
    int volume = 70;      // 0..100
    bool fullscreen = false;
    int widescreen = 2;   // 0 off, 1 glow at the sides, 2 fill (game enlarged, status bar as a strip)
    bool rewind = true;
    bool rumble = true;   // gamepad rumble
    bool spriteLimit = false;
    int slot = 0;         // 0..SLOTS-1
    // Title page
    int startLevel = 0;   // index into levelNames
    const char* const* levelNames = nullptr;
    int levelCount = 0;
    bool hasSaves = false;
};

struct SlotInfo {
    bool used = false;
    std::vector<uint32_t> thumb;   // THUMB_W x THUMB_H ARGB
};

class PauseMenu {
public:
    static const int THUMB_W = 68, THUMB_H = 52, SLOTS = 4;
    enum Key { UP, DOWN, LEFT, RIGHT, OK, BACK };
    enum Result { NONE, CLOSE, CHANGED, SAVE, LOAD, RESET, QUIT, CLEAR_TIMES, RESET_CONTROLS, START, CONTINUE, DEMO };
    enum Page { ROOT, VIDEO, AUDIO, GAMEPLAY, CONTROLS, TITLE, PAGES };

    bool open = false;
    std::string status;   // one-line message shown in the panel
    int capture = -1;     // waiting for a key for this binding (the front-end feeds it)

    void show() { open = true; status.clear(); page = home = ROOT; capture = -1; }
    // The main menu over the demo loop (the game keeps running behind it).
    void showTitle() { open = true; status.clear(); page = home = TITLE; capture = -1; }
    bool title() const { return open && home == TITLE; }
    Result input(Key k, PauseOptions& o);
    // game: the framebuffer (VDP::FB_W x VDP::FB_H); dst gets game + menu.
    void render(const uint32_t* game, uint32_t* dst, const PauseOptions& o, const SlotInfo* slots) const;

private:
    int page = ROOT, home = ROOT;
    void renderTitle(uint32_t* dst, const PauseOptions& o, const SlotInfo* slots) const;
    int sel[PAGES] = {};
};
