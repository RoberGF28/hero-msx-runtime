// In-game pause menu (keyboard or gamepad): settings, save slots with
// thumbnails, reset and quit. Drawn with the runtime's own font.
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
    int reverb = 22;      // 0..100
    int volume = 70;      // 0..100
    bool fullscreen = false;
    int widescreen = 2;   // 0 off, 1 glow at the sides, 2 fill (game enlarged, status bar as a strip)
    bool rewind = true;
    bool rumble = true;   // gamepad rumble
    int slot = 0;         // 0..SLOTS-1
};

struct SlotInfo {
    bool used = false;
    std::vector<uint32_t> thumb;   // THUMB_W x THUMB_H ARGB
};

class PauseMenu {
public:
    static const int THUMB_W = 68, THUMB_H = 52, SLOTS = 4;
    enum Key { UP, DOWN, LEFT, RIGHT, OK, BACK };
    enum Result { NONE, CLOSE, CHANGED, SAVE, LOAD, RESET, QUIT };

    bool open = false;
    std::string status;   // one-line message shown in the panel

    void show() { open = true; status.clear(); }
    Result input(Key k, PauseOptions& o);
    // game: the framebuffer (VDP::FB_W x VDP::FB_H); dst gets game + menu.
    void render(const uint32_t* game, uint32_t* dst, const PauseOptions& o, const SlotInfo* slots) const;

private:
    int sel = 0;
};
