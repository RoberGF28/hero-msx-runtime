// PC front-end: window, scaling/filters, audio, keyboard/gamepad, save states.
#define SDL_MAIN_HANDLED
#include <SDL.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <functional>
#include <filesystem>
#include <algorithm>
#include <cmath>
#include "msx.h"
#include "menu.h"
#include "upscale.h"
#include "view25d.h"
#include "fx.h"
#include "audiofx.h"
#include "transition.h"
#include "events.h"
#include "particles.h"
#include "ambient.h"
#include "layout.h"
#include "grade.h"
#include "background.h"
#include "assist.h"
#include "rewind.h"
#include "pausemenu.h"
#include "ui.h"

// ------------------------------------------------------------------ MSX keys

struct MsxKey { const char* name; int row, bit; SDL_Scancode sc; SDL_Scancode alt; };

static const MsxKey MSX_KEYS[] = {
    {"0", 0, 0, SDL_SCANCODE_0, SDL_SCANCODE_KP_0}, {"1", 0, 1, SDL_SCANCODE_1, SDL_SCANCODE_KP_1},
    {"2", 0, 2, SDL_SCANCODE_2, SDL_SCANCODE_KP_2}, {"3", 0, 3, SDL_SCANCODE_3, SDL_SCANCODE_KP_3},
    {"4", 0, 4, SDL_SCANCODE_4, SDL_SCANCODE_KP_4}, {"5", 0, 5, SDL_SCANCODE_5, SDL_SCANCODE_KP_5},
    {"6", 0, 6, SDL_SCANCODE_6, SDL_SCANCODE_KP_6}, {"7", 0, 7, SDL_SCANCODE_7, SDL_SCANCODE_KP_7},
    {"8", 1, 0, SDL_SCANCODE_8, SDL_SCANCODE_KP_8}, {"9", 1, 1, SDL_SCANCODE_9, SDL_SCANCODE_KP_9},
    {"MINUS", 1, 2, SDL_SCANCODE_MINUS, SDL_SCANCODE_KP_MINUS}, {"CARET", 1, 3, SDL_SCANCODE_EQUALS, SDL_SCANCODE_UNKNOWN},
    {"YEN", 1, 4, SDL_SCANCODE_BACKSLASH, SDL_SCANCODE_UNKNOWN}, {"AT", 1, 5, SDL_SCANCODE_LEFTBRACKET, SDL_SCANCODE_UNKNOWN},
    {"LBRACKET", 1, 6, SDL_SCANCODE_RIGHTBRACKET, SDL_SCANCODE_UNKNOWN}, {"SEMICOLON", 1, 7, SDL_SCANCODE_SEMICOLON, SDL_SCANCODE_UNKNOWN},
    {"COLON", 2, 0, SDL_SCANCODE_APOSTROPHE, SDL_SCANCODE_UNKNOWN}, {"RBRACKET", 2, 1, SDL_SCANCODE_NONUSHASH, SDL_SCANCODE_UNKNOWN},
    {"COMMA", 2, 2, SDL_SCANCODE_COMMA, SDL_SCANCODE_UNKNOWN}, {"PERIOD", 2, 3, SDL_SCANCODE_PERIOD, SDL_SCANCODE_KP_PERIOD},
    {"SLASH", 2, 4, SDL_SCANCODE_SLASH, SDL_SCANCODE_KP_DIVIDE}, {"UNDERSCORE", 2, 5, SDL_SCANCODE_NONUSBACKSLASH, SDL_SCANCODE_UNKNOWN},
    {"A", 2, 6, SDL_SCANCODE_A, SDL_SCANCODE_UNKNOWN}, {"B", 2, 7, SDL_SCANCODE_B, SDL_SCANCODE_UNKNOWN},
    {"C", 3, 0, SDL_SCANCODE_C, SDL_SCANCODE_UNKNOWN}, {"D", 3, 1, SDL_SCANCODE_D, SDL_SCANCODE_UNKNOWN},
    {"E", 3, 2, SDL_SCANCODE_E, SDL_SCANCODE_UNKNOWN}, {"F", 3, 3, SDL_SCANCODE_F, SDL_SCANCODE_UNKNOWN},
    {"G", 3, 4, SDL_SCANCODE_G, SDL_SCANCODE_UNKNOWN}, {"H", 3, 5, SDL_SCANCODE_H, SDL_SCANCODE_UNKNOWN},
    {"I", 3, 6, SDL_SCANCODE_I, SDL_SCANCODE_UNKNOWN}, {"J", 3, 7, SDL_SCANCODE_J, SDL_SCANCODE_UNKNOWN},
    {"K", 4, 0, SDL_SCANCODE_K, SDL_SCANCODE_UNKNOWN}, {"L", 4, 1, SDL_SCANCODE_L, SDL_SCANCODE_UNKNOWN},
    {"M", 4, 2, SDL_SCANCODE_M, SDL_SCANCODE_UNKNOWN}, {"N", 4, 3, SDL_SCANCODE_N, SDL_SCANCODE_UNKNOWN},
    {"O", 4, 4, SDL_SCANCODE_O, SDL_SCANCODE_UNKNOWN}, {"P", 4, 5, SDL_SCANCODE_P, SDL_SCANCODE_UNKNOWN},
    {"Q", 4, 6, SDL_SCANCODE_Q, SDL_SCANCODE_UNKNOWN}, {"R", 4, 7, SDL_SCANCODE_R, SDL_SCANCODE_UNKNOWN},
    {"S", 5, 0, SDL_SCANCODE_S, SDL_SCANCODE_UNKNOWN}, {"T", 5, 1, SDL_SCANCODE_T, SDL_SCANCODE_UNKNOWN},
    {"U", 5, 2, SDL_SCANCODE_U, SDL_SCANCODE_UNKNOWN}, {"V", 5, 3, SDL_SCANCODE_V, SDL_SCANCODE_UNKNOWN},
    {"W", 5, 4, SDL_SCANCODE_W, SDL_SCANCODE_UNKNOWN}, {"X", 5, 5, SDL_SCANCODE_X, SDL_SCANCODE_UNKNOWN},
    {"Y", 5, 6, SDL_SCANCODE_Y, SDL_SCANCODE_UNKNOWN}, {"Z", 5, 7, SDL_SCANCODE_Z, SDL_SCANCODE_UNKNOWN},
    {"SHIFT", 6, 0, SDL_SCANCODE_LSHIFT, SDL_SCANCODE_RSHIFT}, {"CTRL", 6, 1, SDL_SCANCODE_LCTRL, SDL_SCANCODE_RCTRL},
    {"GRAPH", 6, 2, SDL_SCANCODE_LALT, SDL_SCANCODE_UNKNOWN}, {"CAPS", 6, 3, SDL_SCANCODE_CAPSLOCK, SDL_SCANCODE_UNKNOWN},
    {"KANA", 6, 4, SDL_SCANCODE_RALT, SDL_SCANCODE_UNKNOWN},
    {"F1", 6, 5, SDL_SCANCODE_F1, SDL_SCANCODE_UNKNOWN}, {"F2", 6, 6, SDL_SCANCODE_F2, SDL_SCANCODE_UNKNOWN},
    {"F3", 6, 7, SDL_SCANCODE_F3, SDL_SCANCODE_UNKNOWN}, {"F4", 7, 0, SDL_SCANCODE_F4, SDL_SCANCODE_UNKNOWN},
    {"F5", 7, 1, SDL_SCANCODE_F5, SDL_SCANCODE_UNKNOWN}, {"ESC", 7, 2, SDL_SCANCODE_ESCAPE, SDL_SCANCODE_UNKNOWN},
    {"TAB", 7, 3, SDL_SCANCODE_UNKNOWN, SDL_SCANCODE_UNKNOWN}, {"STOP", 7, 4, SDL_SCANCODE_END, SDL_SCANCODE_UNKNOWN},
    {"BS", 7, 5, SDL_SCANCODE_BACKSPACE, SDL_SCANCODE_UNKNOWN}, {"SELECT", 7, 6, SDL_SCANCODE_PAGEUP, SDL_SCANCODE_UNKNOWN},
    {"RETURN", 7, 7, SDL_SCANCODE_RETURN, SDL_SCANCODE_KP_ENTER},
    {"SPACE", 8, 0, SDL_SCANCODE_SPACE, SDL_SCANCODE_UNKNOWN}, {"HOME", 8, 1, SDL_SCANCODE_HOME, SDL_SCANCODE_UNKNOWN},
    {"INS", 8, 2, SDL_SCANCODE_INSERT, SDL_SCANCODE_UNKNOWN}, {"DEL", 8, 3, SDL_SCANCODE_DELETE, SDL_SCANCODE_UNKNOWN},
    {"LEFT", 8, 4, SDL_SCANCODE_LEFT, SDL_SCANCODE_UNKNOWN}, {"UP", 8, 5, SDL_SCANCODE_UP, SDL_SCANCODE_UNKNOWN},
    {"DOWN", 8, 6, SDL_SCANCODE_DOWN, SDL_SCANCODE_UNKNOWN}, {"RIGHT", 8, 7, SDL_SCANCODE_RIGHT, SDL_SCANCODE_UNKNOWN},
};

static const MsxKey* findKey(const std::string& n) {
    for (const MsxKey& k : MSX_KEYS) if (n == k.name) return &k;
    return nullptr;
}

// ------------------------------------------------------------------ config

// The rebindable keyboard actions (hero.ini: key_up, key_down, ...).
static const char* const KEY_ACTIONS[6] = {"up", "down", "left", "right", "fire", "rewind"};
enum { KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT, KEY_FIRE, KEY_REWIND };
// What a gamepad face button can do: FIRE is the joystick trigger, the rest are MSX keys.
static const char* const PAD_CHOICES[] = {"FIRE", "NONE", "SPACE", "RETURN", "ESC", "STOP", "1", "2", "3", "4", "5", "F1", "SHIFT", "CTRL", "GRAPH"};
static const int PAD_CHOICE_COUNT = int(sizeof(PAD_CHOICES) / sizeof(PAD_CHOICES[0]));

// widescreen setting
enum { WIDE_OFF = 0, WIDE_GLOW = 1, WIDE_FILL = 2 };

struct Config {
    std::string rom;
    int scale = 3;
    bool fullscreen = false;
    std::string filter = "hd";          // sharp | smooth | scanlines | crt | hd
    bool integerScale = true;
    bool aspect43 = false;
    int widescreen = WIDE_FILL;         // 16:9 window: game enlarged with the status bar as a strip, or a glow at the sides
    bool spriteLimit = false;           // false = no sprite dropout / flicker
    int volume = 70;
    // gamepad -> MSX mapping
    std::string padA = "FIRE", padB = "FIRE", padX = "FIRE", padY = "FIRE";   // FIRE (joystick trigger), NONE or an MSX key
    std::string padStart = "1", padBack = "STOP";
    bool padToJoystick = true;          // also feed MSX joystick port 1
    bool startMenu = true;              // starting-level menu over the demo loop
    bool view3d = true;                 // 2.5D relief view (F5)
    int view3dCamera = 0;               // index into view25d::CAMERAS (F4); 0 = above-left
    float view3dDepth = 6.0f;           // wall height in pixels
    bool view3dShadows = true;
    // Modern effects (toggle all with F3)
    bool effects = true;                // master switch for the effects below
    bool lighting = true;               // red rock glow, hero lamp, bloom (hd / 2.5D)
    bool livingCamera = true;           // 2.5D camera eases towards the hero
    bool reverb = true;                 // stereo cave reverb
    int reverbAmount = 22;              // 0..100
    bool transitions = true;            // slide between screens
    bool rewind = true;                 // hold Backspace / left shoulder to rewind
    int rewindSeconds = 10;
    bool particles = true;              // sparks, debris, smoke, embers (part of the modern effects)
    bool screenShake = true;            // explosions and deaths shake the picture (modern effects)
    bool rumble = true;                 // gamepad rumble on explosions, kills and deaths
    std::string colourGrade = "original"; // original | vivid | warm | film
    bool vignette = true;               // darker corners (modern effects)
    bool background = true;             // distant rock layer behind the cave (modern effects)
    bool cleanSound = true;             // band-limited sound (no aliasing whine); false = raw chip output
    bool runAhead = false;              // show one frame ahead to cut input lag
    bool assistPower = false, assistLives = false, assistDynamite = false;   // assists
    bool timer = false;                 // speedrun timer with a time per level
    // Keyboard keys for up, down, left, right, fire, rewind
    int keys[6] = {SDL_SCANCODE_UP, SDL_SCANCODE_DOWN, SDL_SCANCODE_LEFT, SDL_SCANCODE_RIGHT, SDL_SCANCODE_SPACE, SDL_SCANCODE_BACKSPACE};
};

static std::string trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
    return a == std::string::npos ? "" : s.substr(a, b - a + 1);
}

static void loadConfig(const std::string& path, Config& c) {
    std::ifstream f(path);
    if (!f) return;
    std::string line;
    while (std::getline(f, line)) {
        line = trim(line);
        if (line.empty() || line[0] == '#' || line[0] == ';') continue;
        size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string k = trim(line.substr(0, eq)), v = trim(line.substr(eq + 1));
        bool b = (v == "1" || v == "true" || v == "yes" || v == "on");
        if (k == "rom") c.rom = v;
        else if (k == "scale") c.scale = std::max(1, std::atoi(v.c_str()));
        else if (k == "fullscreen") c.fullscreen = b;
        else if (k == "filter") c.filter = v;
        else if (k == "integer_scale") c.integerScale = b;
        else if (k == "aspect_4_3") c.aspect43 = b;
        else if (k == "widescreen") c.widescreen = v == "glow" ? WIDE_GLOW : (v == "0" || v == "off") ? WIDE_OFF : WIDE_FILL;
        else if (k == "sprite_limit") c.spriteLimit = b;
        else if (k == "volume") c.volume = std::clamp(std::atoi(v.c_str()), 0, 100);
        else if (k == "pad_a") c.padA = v.empty() ? "FIRE" : v;
        else if (k == "pad_b") c.padB = v.empty() ? "FIRE" : v;
        else if (k == "pad_x") c.padX = v.empty() ? "FIRE" : v;
        else if (k == "pad_y") c.padY = v.empty() ? "FIRE" : v;
        else if (k == "pad_start") c.padStart = v;
        else if (k == "pad_back") c.padBack = v;
        else if (k == "pad_to_joystick") c.padToJoystick = b;
        else if (k == "start_menu") c.startMenu = b;
        else if (k == "view_3d") c.view3d = b;
        else if (k == "view_3d_camera") c.view3dCamera = std::clamp(std::atoi(v.c_str()), 0, view25d::CAMERA_PRESETS - 1);
        else if (k == "view_3d_depth") c.view3dDepth = std::clamp(float(std::atof(v.c_str())), 1.0f, 16.0f);
        else if (k == "view_3d_shadows") c.view3dShadows = b;
        else if (k == "effects") c.effects = b;
        else if (k == "lighting") c.lighting = b;
        else if (k == "living_camera") c.livingCamera = b;
        else if (k == "reverb") c.reverb = b;
        else if (k == "reverb_amount") c.reverbAmount = std::clamp(std::atoi(v.c_str()), 0, 100);
        else if (k == "transitions") c.transitions = b;
        else if (k == "rewind") c.rewind = b;
        else if (k == "rewind_seconds") c.rewindSeconds = std::clamp(std::atoi(v.c_str()), 1, 60);
        else if (k == "particles") c.particles = b;
        else if (k == "screen_shake") c.screenShake = b;
        else if (k == "rumble") c.rumble = b;
        else if (k == "colour_grade" || k == "color_grade") c.colourGrade = grade::NAMES[grade::fromName(v)];
        else if (k == "vignette") c.vignette = b;
        else if (k == "background") c.background = b;
        else if (k == "sound") c.cleanSound = v != "original";
        else if (k == "run_ahead") c.runAhead = b;
        else if (k == "assist_power") c.assistPower = b;
        else if (k == "assist_lives") c.assistLives = b;
        else if (k == "assist_dynamite") c.assistDynamite = b;
        else if (k == "timer") c.timer = b;
        else if (k.rfind("key_", 0) == 0) {
            for (int i = 0; i < 6; i++)
                if (k == std::string("key_") + KEY_ACTIONS[i]) {
                    SDL_Scancode sc = SDL_GetScancodeFromName(v.c_str());
                    if (sc != SDL_SCANCODE_UNKNOWN) c.keys[i] = sc;
                }
        }
    }
}

static void writeConfig(const std::string& path, const Config& c) {
    std::ofstream f(path);
    if (!f) return;
    f << "# H.E.R.O. MSX runtime settings (the pause menu saves its changes here)\n"
         "# Path to your cartridge ROM (relative to this folder or absolute)\n"
         "rom = " << c.rom << "\n"
         "# Window scale factor (window mode)\n"
         "scale = " << c.scale << "\n"
         "fullscreen = " << (c.fullscreen ? 1 : 0) << "\n"
         "# sharp | smooth | scanlines | crt | hd (edge-smoothing upscaler)\n"
         "filter = " << c.filter << "\n"
         "integer_scale = " << (c.integerScale ? 1 : 0) << "\n"
         "# 1 = stretch to 4:3 like a TV, 0 = square pixels\n"
         "aspect_4_3 = " << (c.aspect43 ? 1 : 0) << "\n"
         "# fill = 16:9, game enlarged with the status bar as a strip below; glow = 16:9, game at its own\n"
         "# shape with a soft glow at the sides; off = classic shape with black bars\n"
         "widescreen = " << (c.widescreen == WIDE_FILL ? "fill" : c.widescreen == WIDE_GLOW ? "glow" : "off") << "\n"
         "# 1 = original hardware limit of 4 sprites per line (causes flicker/dropout)\n"
         "sprite_limit = " << (c.spriteLimit ? 1 : 0) << "\n"
         "volume = " << c.volume << "\n"
         "# Keyboard keys (SDL key names: Up, Down, Left, Right, Space, Backspace, Z, Left Ctrl, ...)\n"
         "key_up = " << SDL_GetScancodeName(SDL_Scancode(c.keys[0])) << "\n"
         "key_down = " << SDL_GetScancodeName(SDL_Scancode(c.keys[1])) << "\n"
         "key_left = " << SDL_GetScancodeName(SDL_Scancode(c.keys[2])) << "\n"
         "key_right = " << SDL_GetScancodeName(SDL_Scancode(c.keys[3])) << "\n"
         "key_fire = " << SDL_GetScancodeName(SDL_Scancode(c.keys[4])) << "\n"
         "key_rewind = " << SDL_GetScancodeName(SDL_Scancode(c.keys[5])) << "\n"
         "# Gamepad buttons: FIRE (joystick trigger), NONE, or an MSX key name\n"
         "# (SPACE, RETURN, ESC, F1..F5, A..Z, 0..9, SHIFT, CTRL, ...)\n"
         "pad_a = " << c.padA << "\npad_b = " << c.padB << "\npad_x = " << c.padX << "\npad_y = " << c.padY << "\n"
         "pad_start = " << c.padStart << "\npad_back = " << c.padBack << "\n"
         "# Gamepad d-pad/stick also drives the MSX cursor keys; 1 = additionally drive MSX joystick port 1\n"
         "pad_to_joystick = " << (c.padToJoystick ? 1 : 0) << "\n"
         "# 1 = show the starting-level menu over the demo loop\n"
         "start_menu = " << (c.startMenu ? 1 : 0) << "\n"
         "# 2.5D relief view (toggle with F5). Camera 0..4: above-left, above, above-right, low, steep (F4)\n"
         "view_3d = " << (c.view3d ? 1 : 0) << "\n"
         "view_3d_camera = " << c.view3dCamera << "\n"
         "# Wall height in pixels (1..16)\n"
         "view_3d_depth = " << c.view3dDepth << "\n"
         "view_3d_shadows = " << (c.view3dShadows ? 1 : 0) << "\n"
         "# Modern effects (F3 toggles them all): lighting = red rock glow, hero lamp and bloom\n"
         "# (hd filter and 2.5D view); living_camera = 2.5D camera follows the hero; reverb = stereo cave reverb\n"
         "effects = " << (c.effects ? 1 : 0) << "\n"
         "lighting = " << (c.lighting ? 1 : 0) << "\n"
         "living_camera = " << (c.livingCamera ? 1 : 0) << "\n"
         "reverb = " << (c.reverb ? 1 : 0) << "\n"
         "# Reverb level 0..100\n"
         "reverb_amount = " << c.reverbAmount << "\n"
         "# Slide smoothly between screens\n"
         "transitions = " << (c.transitions ? 1 : 0) << "\n"
         "# Hold Backspace (or the left shoulder button) to rewind; history in seconds (1..60, about 5 MB each)\n"
         "rewind = " << (c.rewind ? 1 : 0) << "\n"
         "rewind_seconds = " << c.rewindSeconds << "\n"
         "# Particles (sparks, debris, smoke, embers) and screen shake; F3 toggles them with the other effects\n"
         "particles = " << (c.particles ? 1 : 0) << "\n"
         "screen_shake = " << (c.screenShake ? 1 : 0) << "\n"
         "# Gamepad rumble on explosions, enemy kills and deaths\n"
         "rumble = " << (c.rumble ? 1 : 0) << "\n"
         "# Colour look: original | vivid | warm | film\n"
         "colour_grade = " << c.colourGrade << "\n"
         "# Darker corners around the play area (part of the modern effects)\n"
         "vignette = " << (c.vignette ? 1 : 0) << "\n"
         "# A distant rock layer behind the open cave, moving with parallax (modern effects)\n"
         "background = " << (c.background ? 1 : 0) << "\n"
         "# clean = band-limited sound without aliasing whine; original = the chip's raw output\n"
         "sound = " << (c.cleanSound ? "clean" : "original") << "\n"
         "# Run-ahead: show the next frame early so the controls answer a frame sooner (costs CPU)\n"
         "run_ahead = " << (c.runAhead ? 1 : 0) << "\n"
         "# Assists: power that never runs out, lives that are not used up, dynamite that is not used up\n"
         "assist_power = " << (c.assistPower ? 1 : 0) << "\n"
         "assist_lives = " << (c.assistLives ? 1 : 0) << "\n"
         "assist_dynamite = " << (c.assistDynamite ? 1 : 0) << "\n"
         "# Speedrun timer with a time per level; best times go to hero_times.txt\n"
         "# (only levels played without assists, rewind or loading count)\n"
         "timer = " << (c.timer ? 1 : 0) << "\n";
}

// The hero is drawn with sprite planes 8-11: two 16x16 pairs, the lower pair 16 pixels down.
static fx::Hero findHero(const MSX& msx) {
    fx::Hero h;
    uint16_t sat = uint16_t(msx.vdp.s.reg[5] << 7);
    auto parked = [](int y) { return y >= 0xC0 && y != 0xFF; };   // off screen (0xFF means one line above the top)
    int y = msx.vdp.peekVram(uint16_t(sat + 8 * 4)), x = msx.vdp.peekVram(uint16_t(sat + 8 * 4 + 1));
    if (parked(y)) {
        // Plane 8 is parked while the laser fires; plane 9 shares its position.
        y = msx.vdp.peekVram(uint16_t(sat + 9 * 4));
        x = msx.vdp.peekVram(uint16_t(sat + 9 * 4 + 1));
    }
    if (parked(y)) return h;
    if (y == 0xFF) y = -1;
    h.visible = true;
    h.x = float(VDP::BORDER_X + x + 8);
    h.y = float(VDP::BORDER_Y + y + 1 + 16);
    return h;
}

// Lights from what is on screen: the laser beam (planes 12-13) and a lit
// dynamite fuse (planes 6-7), found from the sprite pixels the VDP drew.
static void spriteLights(const MSX& msx, int frame, std::vector<fx::Light>& out) {
    uint16_t sat = uint16_t(msx.vdp.s.reg[5] << 7);
    auto box = [&](int plane, int& minX, int& maxX, int& minY, float& avgY) {
        int y = msx.vdp.peekVram(uint16_t(sat + plane * 4)), x = msx.vdp.peekVram(uint16_t(sat + plane * 4 + 1));
        int col = msx.vdp.peekVram(uint16_t(sat + plane * 4 + 3)) & 15;
        if (y == 0xD0 || (y >= 0xC0 && y != 0xFF) || col == 0) return 0;
        if (y == 0xFF) y = -1;
        int x0 = VDP::BORDER_X + x, y0 = VDP::BORDER_Y + y + 1, n = 0;
        float sumY = 0;
        for (int py = std::max(0, y0); py < std::min(VDP::FB_H, y0 + 16); py++)
            for (int px = std::max(0, x0); px < std::min(VDP::FB_W, x0 + 16); px++) {
                size_t i = size_t(py) * VDP::FB_W + px;
                if (msx.vdp.layer[i] != VDP::LAYER_SPRITE || msx.vdp.colorIndex[i] != col) continue;
                minX = std::min(minX, px); maxX = std::max(maxX, px); minY = std::min(minY, py);
                sumY += float(py);
                n++;
            }
        if (n) avgY = sumY / float(n);
        return n;
    };
    float flicker = 0.85f + 0.15f * std::sin(frame * 2.3f) * std::sin(frame * 0.7f);
    // Laser: small red lights strung along the beam.
    for (int plane = 12; plane <= 13; plane++) {
        int minX = VDP::FB_W, maxX = -1, minY = VDP::FB_H;
        float avgY = 0;
        if (box(plane, minX, maxX, minY, avgY) < 3) continue;
        for (float lx = float(minX); lx <= float(maxX) + 0.5f; lx += 6.0f) {
            fx::Light l;
            l.x = lx; l.y = avgY; l.radius = 26.0f;
            l.r = 1.0f; l.g = 0.30f; l.b = 0.18f;
            l.strength = 1.1f * flicker;
            out.push_back(l);
        }
    }
    // Dynamite: a flickering spark at the top of the stick (the fuse).
    for (int plane = 6; plane <= 7; plane++) {
        int pat = msx.vdp.peekVram(uint16_t(sat + plane * 4 + 2));
        if (pat < 64 || pat > 71) continue;
        int minX = VDP::FB_W, maxX = -1, minY = VDP::FB_H;
        float avgY = 0;
        if (box(plane, minX, maxX, minY, avgY) < 2) continue;
        fx::Light l;
        l.x = (minX + maxX) * 0.5f; l.y = float(minY); l.radius = 30.0f;
        l.r = 1.0f; l.g = 0.72f; l.b = 0.30f;
        l.strength = 0.9f + 0.5f * std::fabs(std::sin(frame * 1.7f));
        out.push_back(l);
        break;   // both planes draw the same stick
    }
}

// The glow a dynamite blast throws across the walls, fading over about a second.
struct BlastLight {
    float t = 0, x = 0, y = 0;
    void trigger(const events::Event& e) {
        if (e.type == events::Event::EXPLOSION) { t = 1.0f; x = e.x; y = e.y; }
        else if (e.type == events::Event::WALL_DEBRIS && t > 0) t = std::max(t, 0.8f);   // the fireball after the flash
    }
    void step() { t = t > 0.02f ? t * 0.93f : 0.0f; }
    void add(std::vector<fx::Light>& out) const {
        if (t <= 0) return;
        fx::Light l;
        l.x = x; l.y = y; l.radius = 50.0f + 70.0f * t;
        l.r = 1.0f; l.g = 0.62f; l.b = 0.28f;
        l.strength = 2.2f * t;
        out.push_back(l);
    }
};

// Living camera: ease the 2.5D camera so the viewpoint drifts with the hero.
struct LivingCamera {
    float kx = 0, ky = 0;
    bool primed = false;
    void update(const fx::Hero& hero, float baseKx, float baseKy) {
        float tx = baseKx, ty = baseKy;
        if (hero.visible) {
            float dx = std::clamp((hero.x - VDP::FB_W * 0.5f) / (VDP::FB_W * 0.5f), -1.0f, 1.0f);
            float dy = std::clamp((hero.y - 75.0f) / 67.0f, -1.0f, 1.0f);   // play area is rows 8..141
            tx = baseKx - 0.10f * dx;   // hero on the right: see more of the right-hand faces
            ty = std::max(0.05f, baseKy - 0.08f * dy);
        }
        if (!primed) { kx = tx; ky = ty; primed = true; }
        kx += (tx - kx) * 0.05f;   // about a third of a second to settle
        ky += (ty - ky) * 0.05f;
    }
};

static view25d::Params view3dParams(const Config& c, int camera) {
    view25d::Params p;
    float k = c.view3dDepth / 6.0f;   // scale every height with the wall height
    p.wallHeight *= k;
    p.decoHeight *= k;
    p.spriteFront *= k;
    p.spriteDepth *= k;
    p.kx = view25d::CAMERAS[camera].kx;
    p.ky = view25d::CAMERAS[camera].ky;
    p.shadows = c.view3dShadows;
    return p;
}

// ------------------------------------------------------------------ helpers

static std::string baseDir() {
    char* p = SDL_GetBasePath();
    std::string s = p ? p : "";
    SDL_free(p);
    return s;
}

static bool fileExists(const std::string& p) { std::ifstream f(p, std::ios::binary); return bool(f); }

static bool saveBMP(const uint32_t* pixels, const std::string& path, int w = VDP::FB_W, int h = VDP::FB_H) {
    SDL_Surface* s = SDL_CreateRGBSurfaceWithFormatFrom((void*)pixels, w, h, 32, w * 4, SDL_PIXELFORMAT_ARGB8888);
    if (!s) return false;
    bool ok = SDL_SaveBMP(s, path.c_str()) == 0;
    SDL_FreeSurface(s);
    return ok;
}

// Scripted input for headless testing: "KEY@start-end;KEY@start-end"  (frames)
struct ScriptEvent { const MsxKey* key; int joyBit; int start, end; int menuAct = -1; int pauseAct = -1; int pcKey = 0; };

static std::vector<ScriptEvent> parseScript(const std::string& s) {
    std::vector<ScriptEvent> out;
    std::stringstream ss(s);
    std::string item;
    while (std::getline(ss, item, ';')) {
        size_t at = item.find('@'), dash = item.find('-', at);
        if (at == std::string::npos || dash == std::string::npos) continue;
        std::string name = item.substr(0, at);
        ScriptEvent e{findKey(name), -1, std::atoi(item.substr(at + 1, dash - at - 1).c_str()),
                      std::atoi(item.substr(dash + 1).c_str())};
        static const char* joyNames[] = {"JUP", "JDOWN", "JLEFT", "JRIGHT", "JA", "JB"};
        for (int i = 0; i < 6; i++) if (name == joyNames[i]) e.joyBit = i;
        static const char* menuNames[] = {"MENU_UP", "MENU_DOWN", "MENU_OK", "MENU_ESC"};
        for (int i = 0; i < 4; i++) if (name == menuNames[i]) e.menuAct = i;
        // Pause menu keys (window only): P_UP, P_DOWN, P_LEFT, P_RIGHT, P_OK, P_BACK, and P_OPEN to open it.
        static const char* pauseNames[] = {"P_UP", "P_DOWN", "P_LEFT", "P_RIGHT", "P_OK", "P_BACK", "P_OPEN"};
        for (int i = 0; i < 7; i++) if (name == pauseNames[i]) e.pauseAct = i;
        // PC keys (window only), as if typed: K_Z, K_Left, K_Space ... (SDL key names)
        if (name.rfind("K_", 0) == 0) e.pcKey = SDL_GetScancodeFromName(name.substr(2).c_str());
        if (e.key || e.joyBit >= 0 || e.menuAct >= 0 || e.pauseAct >= 0 || e.pcKey) out.push_back(e);
    }
    return out;
}

// ------------------------------------------------------------------ main

int main(int argc, char** argv) {
    std::string dir = baseDir();
    std::string cfgPath = dir + "hero.ini";
    Config cfg;
    loadConfig(cfgPath, cfg);

    int headlessFrames = 0, shotEvery = 0;
    std::string shotPath, hdShotPath, shot3dPath, script, romArg, wavPath, ramPath;
    int shot3dCamera = 0;
    bool shot3dSharp = false;
    bool traceBios = false;
    bool perfLog = false;
    bool dumpSprites = false;
    bool traceHero = false;
    bool traceSprites = false;   // --trace-sprites: every frame, the planes that are on screen
    bool traceEvents = false;    // --trace-events: print what events::Watcher spots
    int shotFrom = 0, rewindTest = 0;
    std::string menuShotPath;
    std::vector<int> watchAddrs;   // --watch C031,C02C: print these RAM bytes every frame
    int windowShotFrame = -1;      // --window-shot N out.bmp: save the rendered window at emulated frame N
    std::string windowShotPath;
    long traceCount = 0;
    for (int i = 1; i < argc; i++) {
        std::string a = argv[i];
        auto next = [&]() { return i + 1 < argc ? std::string(argv[++i]) : std::string(); };
        if (a == "--headless") headlessFrames = std::atoi(next().c_str());
        else if (a == "--shot") shotPath = next();
        else if (a == "--hd-shot") hdShotPath = next();
        else if (a == "--3d-shot") shot3dPath = next();
        else if (a == "--3d-sharp") shot3dSharp = true;
        else if (a == "--3d-camera")shot3dCamera = std::clamp(std::atoi(next().c_str()), 0, view25d::CAMERA_PRESETS - 1);
        else if (a == "--wav") wavPath = next();
        else if (a == "--dumpram") ramPath = next();
        else if (a == "--shot-every") shotEvery = std::atoi(next().c_str());
        else if (a == "--input") script = next();
        else if (a == "--trace-bios") traceBios = true;
        else if (a == "--perf") perfLog = true;
        else if (a == "--dump-sprites") dumpSprites = true;
        else if (a == "--trace-hero") traceHero = true;
        else if (a == "--trace-sprites") traceSprites = true;
        else if (a == "--trace-events") traceEvents = true;
        else if (a == "--window-shot") { windowShotFrame = std::atoi(next().c_str()); windowShotPath = next(); }
        else if (a == "--shot-from") shotFrom = std::atoi(next().c_str());
        else if (a == "--rewind-test") rewindTest = std::atoi(next().c_str());
        else if (a == "--menu-shot") menuShotPath = next();
        else if (a == "--watch") {
            std::stringstream ws(next());
            std::string h;
            while (std::getline(ws, h, ',')) watchAddrs.push_back(int(std::strtol(h.c_str(), nullptr, 16)));
        }
        else if (a == "--trace") traceCount = std::atol(next().c_str());
        else if (a == "--sprite-limit") cfg.spriteLimit = true;
        else romArg = a;
    }

    // Locate the ROM
    std::string romPath = romArg;
    if (romPath.empty() && !cfg.rom.empty()) romPath = (cfg.rom.find(':') != std::string::npos || cfg.rom[0] == '/' || cfg.rom[0] == '\\') ? cfg.rom : dir + cfg.rom;
    if (romPath.empty()) {
        for (const char* n : {"hero.rom", "roms/hero.rom"}) if (fileExists(dir + n)) { romPath = dir + n; break; }
    }

    MSX msx;
    msx.traceBios = traceBios;
    msx.traceCount = traceCount;
    msx.vdp.spriteLimit = cfg.spriteLimit;
    grade::palette(grade::fromName(cfg.colourGrade), VDP::BASE_PALETTE, msx.vdp.palette);
    msx.psg.volume = cfg.volume / 100.0f;
    msx.psg.clean = cfg.cleanSound;
    std::string err;
    if (romPath.empty() || !msx.loadROM(romPath, err)) {
        std::string msg = romPath.empty()
            ? "No ROM found.\n\nCopy your H.E.R.O. cartridge ROM next to the program as 'hero.rom',\n"
              "or set 'rom = <path>' in hero.ini, or drag the ROM onto hero.exe."
            : "Could not load ROM: " + err;
        if (headlessFrames) std::fprintf(stderr, "%s\n", msg.c_str());
        else SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "H.E.R.O.", msg.c_str(), nullptr);
        return 1;
    }
    if (!fileExists(cfgPath) && !headlessFrames) writeConfig(cfgPath, cfg);

    StartMenu menu;
    menu.enabled = cfg.startMenu;
    static uint32_t disp[VDP::FB_W * VDP::FB_H];   // game picture + menu overlay

    std::vector<ScriptEvent> events = parseScript(script);
    auto applyScript = [&](int frame) {
        for (const ScriptEvent& e : events) {
            bool on = frame >= e.start && frame < e.end;
            if (frame != e.start && frame != e.end) continue;
            if (e.menuAct >= 0 && on) menu.action(StartMenu::Action(e.menuAct));
            if (e.key) msx.setKey(e.key->row, e.key->bit, on);
            if (e.joyBit >= 0) { if (on) msx.joy[0] |= 1 << e.joyBit; else msx.joy[0] &= ~(1 << e.joyBit); }
        }
    };

    // ---------------- headless test mode
    if (headlessFrames > 0) {
        SDL_Init(0);
        std::vector<float> audioOut;   // interleaved stereo
        AudioFX headlessFx;
        ScreenTransition htrans;
        // The main menu over the demo, as the window shows it.
        PauseMenu titleMenu;
        PauseOptions titleOpts;
        titleOpts.levelNames = StartMenu::LEVEL_NAMES;
        titleOpts.levelCount = StartMenu::LEVELS;
        SlotInfo noSlots[PauseMenu::SLOTS];
        auto renderMenus = [&]() {
            if (menu.visible) {
                if (!titleMenu.open) titleMenu.showTitle();
                titleMenu.render(msx.vdp.fb, disp, titleOpts, noSlots);
            } else {
                titleMenu.open = false;
                std::memcpy(disp, msx.vdp.fb, sizeof(disp));
            }
        };
        events::Watcher hwatch;
        particles::System hparts;
        hparts.embers = cfg.particles;
        BlastLight hblast;
        Rewind headlessRewind;
        if (rewindTest) headlessRewind.setCapacity(rewindTest);
        headlessFx.enabled = cfg.reverb;
        headlessFx.amount = cfg.reverbAmount / 100.0f;
        for (int f = 0; f < headlessFrames; f++) {
            applyScript(f);
            menu.frame(msx);
            msx.runFrame();
            {
                static assist::Helper hhelper;   // assists in headless runs too (for testing)
                assist::Options ho;
                ho.power = cfg.assistPower; ho.lives = cfg.assistLives; ho.dynamite = cfg.assistDynamite;
                hhelper.apply(msx, ho);
            }
            if (traceHero) {
                static std::vector<uint32_t> prevFb(msx.vdp.fb, msx.vdp.fb + VDP::FB_W * VDP::FB_H);
                int changed = 0, total = 0;
                for (int y = VDP::BORDER_Y; y < 142; y++)
                    for (int x = VDP::BORDER_X; x < VDP::FB_W - VDP::BORDER_X; x++, total++)
                        changed += msx.vdp.fb[y * VDP::FB_W + x] != prevFb[y * VDP::FB_W + x];
                std::copy(msx.vdp.fb, msx.vdp.fb + VDP::FB_W * VDP::FB_H, prevFb.begin());
                fx::Hero h = findHero(msx);
                std::printf("frame %4d hero %s %5.0f %5.0f  play changed %5.1f%%\n", f, h.visible ? "at" : "--", h.x, h.y,
                            100.0 * changed / total);
            }
            hwatch.observe(msx, findHero(msx));
            hblast.step();
            for (const events::Event& e : hwatch.events) hblast.trigger(e);
            if (cfg.particles) {
                for (const events::Event& e : hwatch.events) hparts.spawn(e);
                hparts.step(msx.vdp.layer, msx.vdp.colorIndex);
            }
            if (traceEvents)
                for (const events::Event& e : hwatch.events) {
                    static const char* const names[] = {"explosion", "wall debris", "enemy hit", "enemy kill", "death", "laser spark", "screen change"};
                    std::printf("frame %4d  %-13s at %5.1f,%5.1f  pixels %zu\n", f, names[e.type], e.x, e.y, e.pixels.size());
                }
            if (traceSprites) {
                uint16_t sat = uint16_t(msx.vdp.s.reg[5] << 7);
                std::printf("frame %4d", f);
                for (int n = 0; n < 16; n++) {
                    uint8_t y = msx.vdp.peekVram(uint16_t(sat + n * 4));
                    if (y == 0xD0) break;
                    if (y >= 0xC0 && y < 0xE0) continue;   // parked off screen
                    std::printf("  %d:%d,%d p%d c%d", n, msx.vdp.peekVram(uint16_t(sat + n * 4 + 1)), y,
                                msx.vdp.peekVram(uint16_t(sat + n * 4 + 2)), msx.vdp.peekVram(uint16_t(sat + n * 4 + 3)) & 15);
                }
                std::printf("\n");
            }
            if (!watchAddrs.empty()) {
                std::printf("frame %4d", f);
                for (int a : watchAddrs) std::printf("  %04X=%3d", a, msx.ramData()[a & 0xFFFF]);
                std::printf("\n");
            }
            if (!wavPath.empty()) headlessFx.process(msx.psg.samples.data(), int(msx.psg.samples.size()), audioOut);
            msx.psg.samples.clear();
            if (rewindTest) headlessRewind.push(msx);
            // Same screen-transition handling as the live picture (1x, flat).
            renderMenus();
            htrans.enabled = cfg.transitions;
            htrans.observe(msx.vdp.fb, findHero(msx));
            if (!menu.visible) htrans.process(disp, 1);
            if (!menu.visible && !htrans.active()) hparts.render(disp, 1, 0, 0);
            if (shotEvery && !shotPath.empty() && f >= shotFrom && f % shotEvery == shotEvery - 1) {
                char buf[512];
                std::snprintf(buf, sizeof(buf), "%s_%05d.bmp", shotPath.c_str(), f + 1);
                saveBMP(disp, buf);
            }
        }
        if (rewindTest) {
            int stepped = 0;
            while (stepped < rewindTest && headlessRewind.pop(msx)) stepped++;
            std::printf("rewound %d frames\n", stepped);
            renderMenus();
        }
        if (!shotPath.empty() && !shotEvery) saveBMP(disp, shotPath);
        if (!menuShotPath.empty()) {
            PauseMenu pm;
            PauseOptions po;
            static const char* const camNames[] = {"above-left", "above", "above-right", "low", "steep"};
            static const char* const filtNames[] = {"sharp", "smooth", "scanlines", "crt", "hd"};
            po.cameraNames = camNames; po.cameraCount = 5;
            po.filterNames = filtNames; po.filterCount = 5; po.filter = 4;
            po.gradeNames = grade::NAMES; po.gradeCount = grade::MODES;
            po.padNames = PAD_CHOICES; po.padCount = PAD_CHOICE_COUNT;
            for (int i = 0; i < PauseOptions::KEYS; i++) po.keyNames[i] = SDL_GetScancodeName(SDL_Scancode(cfg.keys[i]));
            SlotInfo sl[PauseMenu::SLOTS];
            sl[0].used = true;
            sl[0].thumb.resize(size_t(PauseMenu::THUMB_W) * PauseMenu::THUMB_H);
            for (int y = 0; y < PauseMenu::THUMB_H; y++)
                for (int x = 0; x < PauseMenu::THUMB_W; x++) sl[0].thumb[size_t(y) * PauseMenu::THUMB_W + x] = msx.vdp.fb[(y * 4) * VDP::FB_W + x * 4];
            pm.show();
            pm.status = "SAVED TO SLOT 1";
            std::vector<uint32_t> img(size_t(VDP::FB_W) * VDP::FB_H);
            pm.render(msx.vdp.fb, img.data(), po, sl);
            saveBMP(img.data(), menuShotPath);
            // Then each page the root links to (rows 4, 5, 6...), saved as <name>_page1.bmp and on.
            std::string base = menuShotPath.size() > 4 ? menuShotPath.substr(0, menuShotPath.size() - 4) : menuShotPath;
            for (int p = 1; p < PauseMenu::PAGES; p++) {
                pm = PauseMenu();
                pm.show();
                for (int i = 0; i < 3 + p; i++) pm.input(PauseMenu::DOWN, po);
                pm.input(PauseMenu::OK, po);
                pm.render(msx.vdp.fb, img.data(), po, sl);
                saveBMP(img.data(), base + "_page" + std::to_string(p) + ".bmp");
            }
        }
        if (!hdShotPath.empty()) {
            std::vector<uint32_t> hd(size_t(VDP::FB_W) * VDP::FB_H * upscale::FACTOR * upscale::FACTOR);
            Uint64 t0 = SDL_GetPerformanceCounter();
            upscale::scale(disp, VDP::FB_W, VDP::FB_H, hd.data());
            double ms = double(SDL_GetPerformanceCounter() - t0) * 1000.0 / double(SDL_GetPerformanceFrequency());
            std::printf("hd upscale: %.2f ms\n", ms);
            if (cfg.lighting) {
                fx::Settings fs;
                std::vector<fx::Light> ls;
                spriteLights(msx, headlessFrames, ls);
                hblast.add(ls);
                fx::build(msx.vdp.fb, msx.vdp.layer, msx.vdp.colorIndex, VDP::FB_W, VDP::FB_H, findHero(msx), fs, ls.data(), int(ls.size()));
                fx::apply(hd.data(), upscale::FACTOR);
            }
            if (cfg.particles) hparts.render(hd.data(), upscale::FACTOR, 0, 0);
            saveBMP(hd.data(), hdShotPath, VDP::FB_W * upscale::FACTOR, VDP::FB_H * upscale::FACTOR);
        }
        if (!shot3dPath.empty()) {
            const int F = view25d::FACTOR;
            std::vector<uint32_t> img(size_t(VDP::FB_W) * VDP::FB_H * F * F);
            view25d::Params vp = view3dParams(cfg, shot3dCamera);
            Uint64 t0 = SDL_GetPerformanceCounter();
            const int RUNS = 20;
            bool smooth = cfg.filter == "hd" && !shot3dSharp;
            std::vector<uint32_t> smoothCol(smooth ? img.size() : 0);
            std::vector<int32_t> owner(smooth ? img.size() : 0);
            for (int r = 0; r < RUNS; r++) {
                if (smooth) {
                    upscale::scale(disp, VDP::FB_W, VDP::FB_H, smoothCol.data(), owner.data());
                    view25d::render(msx.vdp.fb, msx.vdp.layer, msx.vdp.colorIndex, VDP::FB_W, VDP::FB_H, img.data(), vp,
                                    smoothCol.data(), owner.data());
                } else {
                    view25d::render(msx.vdp.fb, msx.vdp.layer, msx.vdp.colorIndex, VDP::FB_W, VDP::FB_H, img.data(), vp);
                }
            }
            double ms = double(SDL_GetPerformanceCounter() - t0) * 1000.0 / double(SDL_GetPerformanceFrequency()) / RUNS;
            std::printf("2.5D render (%s, %s): %.2f ms\n", view25d::CAMERAS[shot3dCamera].name,
                        smooth ? "hd" : "sharp", ms);
            if (cfg.lighting) {
                fx::Settings fs;
                fx::Hero hero = findHero(msx);
                std::vector<uint32_t> scratch(img.size());
                double msBuild = 0, msApply = 0;
                for (int r = 0; r < RUNS; r++) {
                    std::copy(img.begin(), img.end(), scratch.begin());
                    t0 = SDL_GetPerformanceCounter();
                    std::vector<fx::Light> ls;
                    spriteLights(msx, headlessFrames, ls);
                    hblast.add(ls);
                    fx::build(msx.vdp.fb, msx.vdp.layer, msx.vdp.colorIndex, VDP::FB_W, VDP::FB_H, hero, fs, ls.data(), int(ls.size()));
                    Uint64 t1 = SDL_GetPerformanceCounter();
                    fx::apply(scratch.data(), F);
                    Uint64 t2 = SDL_GetPerformanceCounter();
                    msBuild += double(t1 - t0) * 1000.0 / double(SDL_GetPerformanceFrequency()) / RUNS;
                    msApply += double(t2 - t1) * 1000.0 / double(SDL_GetPerformanceFrequency()) / RUNS;
                }
                img = scratch;
                std::printf("lighting: build %.2f ms, apply %.2f ms (hero %s at %.0f,%.0f)\n", msBuild, msApply,
                            hero.visible ? "visible" : "hidden", hero.x, hero.y);
            }
            if (cfg.particles) hparts.render(img.data(), F, vp.kx, vp.ky);
            saveBMP(img.data(), shot3dPath, VDP::FB_W * F, VDP::FB_H * F);
        }
        if (!ramPath.empty()) { std::ofstream r(ramPath, std::ios::binary); r.write((const char*)msx.ramData() + 0xC000, 0x2000); }
        if (dumpSprites) {
            uint16_t sat = uint16_t(msx.vdp.s.reg[5] << 7);
            for (int n = 0; n < 32; n++) {
                uint8_t y = msx.vdp.peekVram(uint16_t(sat + n * 4)), x = msx.vdp.peekVram(uint16_t(sat + n * 4 + 1));
                uint8_t pat = msx.vdp.peekVram(uint16_t(sat + n * 4 + 2)), col = msx.vdp.peekVram(uint16_t(sat + n * 4 + 3));
                if (y == 0xD0) { std::printf("sprite %d: end\n", n); break; }
                std::printf("sprite %2d: x=%3d y=%3d pattern=%3d color=%2d\n", n, x, y, pat, col & 15);
            }
        }
        if (!wavPath.empty()) {
            std::ofstream w(wavPath, std::ios::binary);
            uint32_t n = uint32_t(audioOut.size()), dataBytes = n * 2, rate = 44100, byteRate = rate * 4;
            uint16_t fmt = 1, ch = 2, align = 4, bits = 16;
            uint32_t riff = 36 + dataBytes, fmtLen = 16;
            w.write("RIFF", 4); w.write((char*)&riff, 4); w.write("WAVEfmt ", 8); w.write((char*)&fmtLen, 4);
            w.write((char*)&fmt, 2); w.write((char*)&ch, 2); w.write((char*)&rate, 4); w.write((char*)&byteRate, 4);
            w.write((char*)&align, 2); w.write((char*)&bits, 2); w.write("data", 4); w.write((char*)&dataBytes, 4);
            float peak = 0;
            for (float s : audioOut) {
                peak = std::max(peak, std::fabs(s));
                int16_t v = int16_t(std::clamp(s, -1.0f, 1.0f) * 32767);
                w.write((char*)&v, 2);
            }
            std::printf("wrote %u samples, peak %.3f\n", n, peak);
        }
        std::printf("ran %d frames, PC=%04X\n", headlessFrames, msx.cpu.s.pc.w);
        SDL_Quit();
        return 0;
    }

    // ---------------- interactive
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER) != 0) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "H.E.R.O.", SDL_GetError(), nullptr);
        return 1;
    }
    std::string mapPath = dir + "gamecontrollerdb.txt";
    if (fileExists(mapPath)) SDL_GameControllerAddMappingsFromFile(mapPath.c_str());

    SDL_Window* win = SDL_CreateWindow("H.E.R.O.", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                       cfg.widescreen != WIDE_OFF ? VDP::FB_H * cfg.scale * 16 / 9 : VDP::FB_W * cfg.scale, VDP::FB_H * cfg.scale,
                                       SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI |
                                           (cfg.fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0));
    SDL_Renderer* ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!ren) ren = SDL_CreateRenderer(win, -1, 0);
    SDL_Texture* tex = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, VDP::FB_W, VDP::FB_H);
    const int HD_W = VDP::FB_W * upscale::FACTOR, HD_H = VDP::FB_H * upscale::FACTOR;
    SDL_Texture* texHD = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, HD_W, HD_H);
    if (texHD) SDL_SetTextureScaleMode(texHD, SDL_ScaleModeLinear);
    // Lighting maps, stretched over the picture with multiply and add blending.
    SDL_Texture* texMul = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, VDP::FB_W, VDP::FB_H);
    SDL_Texture* texAdd = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, VDP::FB_W, VDP::FB_H);
    bool lightingOk = texMul && texAdd &&
                      SDL_SetTextureBlendMode(texMul, SDL_BLENDMODE_MOD) == 0 &&
                      SDL_SetTextureBlendMode(texAdd, SDL_BLENDMODE_ADD) == 0;
    if (lightingOk) {
        SDL_SetTextureScaleMode(texMul, SDL_ScaleModeLinear);
        SDL_SetTextureScaleMode(texAdd, SDL_ScaleModeLinear);
    }
    // "<< REWIND" badge: drawn once into its own texture and laid over the finished
    // picture, so the filters, the 2.5D relief and the lighting never touch it.
    const int BADGE_W = ui::textWidth("<< REWIND", 1) + 12, BADGE_H = 16;
    SDL_Texture* texBadge = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, VDP::FB_W, VDP::FB_H);
    if (texBadge) {
        std::vector<uint32_t> badge(size_t(VDP::FB_W) * VDP::FB_H, 0);
        ui::fillRect(badge.data(), 0, 0, BADGE_W, BADGE_H, 0xC8101018);
        ui::fillRect(badge.data(), 0, 0, 2, BADGE_H, 0xFFFFD040);
        ui::drawText(badge.data(), 6, 3, "<< REWIND", 1, 0xFFFFD040);
        SDL_UpdateTexture(texBadge, nullptr, badge.data(), VDP::FB_W * 4);
        SDL_SetTextureBlendMode(texBadge, SDL_BLENDMODE_BLEND);
        SDL_SetTextureScaleMode(texBadge, SDL_ScaleModeNearest);
    }
    // Soft round dot for glowing particles and smoke (white; the particle colour is applied per vertex).
    const int SOFT = 32;
    SDL_Texture* texSoft = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, SOFT, SOFT);
    if (texSoft) {
        std::vector<uint32_t> dot(size_t(SOFT) * SOFT);
        for (int y = 0; y < SOFT; y++)
            for (int x = 0; x < SOFT; x++) {
                float dx = (x + 0.5f) / (SOFT / 2.0f) - 1, dy = (y + 0.5f) / (SOFT / 2.0f) - 1;
                float d = std::min(1.0f, std::sqrt(dx * dx + dy * dy));
                dot[size_t(y) * SOFT + x] = (uint32_t((1 - d) * (1 - d) * 255.0f + 0.5f) << 24) | 0xFFFFFF;
            }
        SDL_UpdateTexture(texSoft, nullptr, dot.data(), SOFT * 4);
        SDL_SetTextureScaleMode(texSoft, SDL_ScaleModeLinear);
    }
    // Vignette: darker corners, multiplied over the play area.
    const int VIG = 64;
    // Speedrun timer text.
    const int TIMER_W = 114, TIMER_H = 21;
    SDL_Texture* texTimer = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, TIMER_W, TIMER_H);
    if (texTimer) SDL_SetTextureBlendMode(texTimer, SDL_BLENDMODE_BLEND);
    SDL_Texture* texVig = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, VIG, VIG);
    // Background depth layer: a generated rock tile, repeated behind the open cave.
    SDL_Texture* texBg = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, background::SIZE, background::SIZE);
    if (texBg) {
        std::vector<uint32_t> t;
        background::generate(t);
        SDL_UpdateTexture(texBg, nullptr, t.data(), background::SIZE * 4);
        SDL_SetTextureScaleMode(texBg, SDL_ScaleModeLinear);
    }
    if (texVig) {
        std::vector<uint32_t> v;
        grade::vignette(VIG, 0.42f, v);
        SDL_UpdateTexture(texVig, nullptr, v.data(), VIG * 4);
        SDL_SetTextureScaleMode(texVig, SDL_ScaleModeLinear);
        SDL_SetTextureBlendMode(texVig, SDL_BLENDMODE_MOD);
    }
    // Widescreen side glow: small, stretched with bilinear filtering, dimmed and cooled.
    SDL_Texture* texAmb = SDL_CreateTexture(ren, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, ambient::W, ambient::H);
    if (texAmb) {
        SDL_SetTextureScaleMode(texAmb, SDL_ScaleModeLinear);
        SDL_SetTextureColorMod(texAmb, 128, 128, 142);
    }
    ambient::Glow ambientGlow;
    std::vector<uint32_t> hdBuf(size_t(HD_W) * HD_H);
    std::vector<uint32_t> smoothBuf(size_t(HD_W) * HD_H);   // hd colours feeding the 2.5D view
    std::vector<int32_t> ownerBuf(size_t(HD_W) * HD_H);
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);

    SDL_AudioSpec want{}, have{};
    want.freq = 44100;
    want.format = AUDIO_F32SYS;
    want.channels = 2;
    want.samples = 512;
    SDL_AudioDeviceID audio = SDL_OpenAudioDevice(nullptr, 0, &want, &have, 0);   // SDL converts if needed
    if (audio) SDL_PauseAudioDevice(audio, 0);
    AudioFX audioFx(want.freq);
    audioFx.enabled = cfg.reverb;
    audioFx.amount = cfg.reverbAmount / 100.0f;
    std::vector<float> stereo;

    SDL_GameController* pad = nullptr;
    for (int i = 0; i < SDL_NumJoysticks() && !pad; i++)
        if (SDL_IsGameController(i)) pad = SDL_GameControllerOpen(i);

    const char* filters[] = {"sharp", "smooth", "scanlines", "crt", "hd"};
    const int FILTERS = 5, FILTER_HD = 4;
    int filterIdx = FILTER_HD;
    for (int i = 0; i < FILTERS; i++) if (cfg.filter == filters[i]) filterIdx = i;
    if (filterIdx == FILTER_HD && !texHD) filterIdx = 2;

    std::string osd;
    Uint32 osdUntil = 0;
    auto notify = [&](const std::string& m) {
        osd = m;
        osdUntil = SDL_GetTicks() + 1500;
        SDL_SetWindowTitle(win, ("H.E.R.O. - " + m).c_str());
    };

    // Gamepad state -> MSX
    uint8_t padDirs = 0;            // bit0 up,1 down,2 left,3 right
    // Face buttons: FIRE is the joystick trigger; anything else is the MSX key it names.
    std::map<int, const MsxKey*> padButtonKeys;
    std::map<int, bool> padFire;
    auto rebuildPad = [&]() {
        padButtonKeys = {
            {SDL_CONTROLLER_BUTTON_A, findKey(cfg.padA)}, {SDL_CONTROLLER_BUTTON_B, findKey(cfg.padB)},
            {SDL_CONTROLLER_BUTTON_X, findKey(cfg.padX)}, {SDL_CONTROLLER_BUTTON_Y, findKey(cfg.padY)},
            {SDL_CONTROLLER_BUTTON_START, findKey(cfg.padStart)}, {SDL_CONTROLLER_BUTTON_BACK, findKey(cfg.padBack)},
        };
        padFire = {{SDL_CONTROLLER_BUTTON_A, cfg.padA == "FIRE"}, {SDL_CONTROLLER_BUTTON_B, cfg.padB == "FIRE"},
                   {SDL_CONTROLLER_BUTTON_X, cfg.padX == "FIRE"}, {SDL_CONTROLLER_BUTTON_Y, cfg.padY == "FIRE"}};
    };
    rebuildPad();
    uint8_t padButtonsJoy = 0;
    uint8_t kbdDirs = 0;
    int stickZone = 0, stickZoneX = 0;

    auto refreshDirections = [&]() {
        uint8_t d = padDirs;
        msx.setKey(8, 5, (d & 1) || (kbdDirs & 1));
        msx.setKey(8, 6, (d & 2) || (kbdDirs & 2));
        msx.setKey(8, 4, (d & 4) || (kbdDirs & 4));
        msx.setKey(8, 7, (d & 8) || (kbdDirs & 8));
        msx.joy[0] = cfg.padToJoystick ? uint8_t(d | padButtonsJoy) : 0;
    };

    static_assert(view25d::FACTOR == upscale::FACTOR, "2.5D view shares the hd texture");
    bool view3d = cfg.view3d && texHD;
    int camera = cfg.view3dCamera;
    view25d::Params viewParams = view3dParams(cfg, camera);
    bool modernFx = cfg.effects && (cfg.lighting || cfg.livingCamera || cfg.reverb || cfg.particles || cfg.screenShake);   // F3 toggles all of them
    LivingCamera livingCam;
    fx::Settings fxSettings;
    BlastLight blast;                    // dynamite blast glow on the walls
    bool runAhead = cfg.runAhead;
    std::vector<uint8_t> aheadState;     // run-ahead snapshot
    fx::Hero aheadHero;                  // where the hero is in the frame on show
    bool aheadShown = false;             // the picture is a run-ahead frame
    // Assists and the speedrun timer.
    assist::Options assists;
    assists.power = cfg.assistPower; assists.lives = cfg.assistLives; assists.dynamite = cfg.assistDynamite;
    assist::Helper helper;
    assist::Timer timer;
    timer.path = dir + "hero_times.txt";
    timer.load();
    background::Parallax bgPar;          // where the far rock layer sits
    fx::Hero lastHero;                   // last place the hero was seen (for screen changes)
    std::vector<fx::Light> frameLights;

    // ---- particles, screen shake, rumble (driven by events the watcher spots)
    events::Watcher watcher;
    particles::System parts;
    float shake = 0;                  // current shake strength, framebuffer pixels
    uint32_t shakeSeed = 0x2545F491u;
    std::vector<particles::Quad> quads;
    std::vector<SDL_Vertex> vGlow, vSmoke, vSolid;
    std::vector<int> quadIndex;
    auto rumble = [&](Uint16 low, Uint16 high, Uint32 ms) {
        if (pad && cfg.rumble) SDL_GameControllerRumble(pad, low, high, ms);
    };
    auto react = [&](const events::Event& e) {
        bool fxOn = modernFx && cfg.screenShake;
        switch (e.type) {
        case events::Event::EXPLOSION:
            rumble(0xB000, 0xFFFF, 320);
            if (fxOn) shake = std::max(shake, 3.0f);
            break;
        case events::Event::WALL_DEBRIS: rumble(0x6000, 0x3000, 180); break;
        case events::Event::ENEMY_HIT: rumble(0x1800, 0x4000, 60); break;
        case events::Event::ENEMY_KILL:
            rumble(0x5000, 0x7000, 140);
            if (fxOn) shake = std::max(shake, 1.0f);
            break;
        case events::Event::DEATH:
            rumble(0xFFFF, 0x6000, 450);
            if (fxOn) shake = std::max(shake, 2.2f);
            break;
        default: break;
        }
    };
    auto effectsReset = [&]() {   // after a jump in time: nothing carries over
        watcher.reset();
        parts.clear();
        shake = 0;
        blast = BlastLight();
        bgPar.primed = false;
        aheadShown = false;
        helper.reset();
    };

    bool running = true, paused = false, fast = false;
    int frame = 0, loops = 0;   // emulated frames; displayed frames (they differ while paused)

    // ---- smooth screen transitions, rewind, pause menu
    ScreenTransition trans;
    Rewind rewinder;
    bool rewindOn = cfg.rewind;
    if (rewindOn) rewinder.setCapacity(cfg.rewindSeconds * 60);
    bool rewinding = false, rewindEmptyShown = false;

    PauseMenu pmenu;
    SlotInfo slots[PauseMenu::SLOTS];
    PauseOptions opts;
    static const char* const CAMERA_NAMES[view25d::CAMERA_PRESETS] = {
        view25d::CAMERAS[0].name, view25d::CAMERAS[1].name, view25d::CAMERAS[2].name,
        view25d::CAMERAS[3].name, view25d::CAMERAS[4].name};
    opts.cameraNames = CAMERA_NAMES;
    opts.cameraCount = view25d::CAMERA_PRESETS;
    opts.filterNames = filters;
    opts.filterCount = FILTERS;
    opts.gradeNames = grade::NAMES;
    opts.gradeCount = grade::MODES;
    opts.levelNames = StartMenu::LEVEL_NAMES;
    opts.levelCount = StartMenu::LEVELS;

    // Slot 1 keeps the old hero.state name; a thumbnail follows the snapshot in the file.
    static const char THUMB_MAGIC[8] = {'H', 'E', 'R', 'O', 'T', 'H', 'M', 'B'};
    auto slotPath = [&](int i) { return i == 0 ? dir + "hero.state" : dir + "hero" + std::to_string(i + 1) + ".state"; };
    auto makeThumb = [&]() {
        std::vector<uint32_t> t(size_t(PauseMenu::THUMB_W) * PauseMenu::THUMB_H);
        for (int y = 0; y < PauseMenu::THUMB_H; y++)
            for (int x = 0; x < PauseMenu::THUMB_W; x++) {
                uint32_t r = 0, g = 0, b = 0;
                for (int dy = 0; dy < 4; dy++)
                    for (int dx = 0; dx < 4; dx++) {
                        uint32_t p = msx.vdp.fb[(y * 4 + dy) * VDP::FB_W + x * 4 + dx];
                        r += (p >> 16) & 0xFF; g += (p >> 8) & 0xFF; b += p & 0xFF;
                    }
                t[size_t(y) * PauseMenu::THUMB_W + x] = 0xFF000000u | ((r / 16) << 16) | ((g / 16) << 8) | (b / 16);
            }
        return t;
    };
    auto readSlot = [&](int i) {
        SlotInfo& s = slots[i];
        s = SlotInfo();
        std::ifstream f(slotPath(i), std::ios::binary);
        if (!f) return;
        s.used = true;
        f.seekg(std::streamoff(msx.stateSize()));
        char magic[8];
        if (!f.read(magic, 8) || std::memcmp(magic, THUMB_MAGIC, 8) != 0) return;
        s.thumb.resize(size_t(PauseMenu::THUMB_W) * PauseMenu::THUMB_H);
        if (!f.read(reinterpret_cast<char*>(s.thumb.data()), std::streamsize(s.thumb.size() * 4))) s.thumb.clear();
    };
    auto saveSlot = [&](int i) {
        std::vector<uint8_t> state;
        msx.saveState(state);
        std::vector<uint32_t> thumb = makeThumb();
        std::ofstream f(slotPath(i), std::ios::binary);
        if (!f) return false;
        f.write(reinterpret_cast<const char*>(state.data()), std::streamsize(state.size()));
        f.write(THUMB_MAGIC, 8);
        f.write(reinterpret_cast<const char*>(thumb.data()), std::streamsize(thumb.size() * 4));
        if (!f) return false;
        f.close();
        readSlot(i);
        return true;
    };
    auto loadSlot = [&](int i) {
        if (!msx.loadState(slotPath(i))) return false;
        timer.taint();
        msx.vdp.redraw();
        rewinder.clear();
        trans.cancel();
        effectsReset();
        livingCam.primed = false;
        return true;
    };
    for (int i = 0; i < PauseMenu::SLOTS; i++) readSlot(i);

    auto releaseInputs = [&]() {   // nothing stays held while a menu or rewind takes over
        std::memset(msx.keyMatrix, 0xFF, sizeof(msx.keyMatrix));
        kbdDirs = padDirs = 0;
        padButtonsJoy = 0;
        refreshDirections();
    };
    // Settings changed in the menu or with the F keys go back into hero.ini,
    // written when the menu closes and when the program ends.
    bool settingsDirty = false;
    auto syncConfig = [&]() {
        cfg.view3d = view3d;
        cfg.view3dCamera = camera;
        cfg.filter = filters[filterIdx];
        cfg.effects = modernFx;
        cfg.rewind = rewindOn;
        cfg.spriteLimit = msx.vdp.spriteLimit;
        settingsDirty = true;
    };
    auto saveSettings = [&]() {
        if (!settingsDirty) return;
        writeConfig(cfgPath, cfg);
        settingsDirty = false;
    };
    // Controls page: keys and pad buttons as the menu shows them.
    int padShown[PauseOptions::PADS] = {};
    auto syncControls = [&]() {
        opts.padNames = PAD_CHOICES;
        opts.padCount = PAD_CHOICE_COUNT;
        for (int i = 0; i < PauseOptions::KEYS; i++) {
            opts.keys[i] = cfg.keys[i];
            const char* n = SDL_GetScancodeName(SDL_Scancode(cfg.keys[i]));
            opts.keyNames[i] = n && *n ? n : "?";
        }
        const std::string* pads[PauseOptions::PADS] = {&cfg.padA, &cfg.padB, &cfg.padX, &cfg.padY};
        for (int p = 0; p < PauseOptions::PADS; p++) {
            int idx = 0;   // a key from hero.ini that isn't in the list shows as FIRE until changed here
            for (int c = 0; c < PAD_CHOICE_COUNT; c++) if (*pads[p] == PAD_CHOICES[c]) idx = c;
            opts.pad[p] = padShown[p] = idx;
        }
    };
    auto bindKey = [&](int action, SDL_Scancode sc) {
        int old = cfg.keys[action];
        for (int j = 0; j < PauseOptions::KEYS; j++)
            if (j != action && cfg.keys[j] == sc) cfg.keys[j] = old;   // swap with the action that had it
        cfg.keys[action] = sc;
        syncControls();
        syncConfig();
    };
    auto applyControls = [&]() {
        std::string* pads[PauseOptions::PADS] = {&cfg.padA, &cfg.padB, &cfg.padX, &cfg.padY};
        for (int p = 0; p < PauseOptions::PADS; p++)
            if (opts.pad[p] != padShown[p]) { *pads[p] = PAD_CHOICES[opts.pad[p]]; padShown[p] = opts.pad[p]; }
        rebuildPad();
    };
    auto resetControls = [&]() {
        Config d;
        std::copy(d.keys, d.keys + 6, cfg.keys);
        cfg.padA = d.padA; cfg.padB = d.padB; cfg.padX = d.padX; cfg.padY = d.padY;
        rebuildPad();
        syncControls();
        syncConfig();
    };
    // The newest save slot (by file time), or -1 when there are none.
    auto newestSlot = [&]() {
        int best = -1;
        std::filesystem::file_time_type bestTime{};
        for (int i = 0; i < PauseMenu::SLOTS; i++) {
            if (!slots[i].used) continue;
            std::error_code ec;
            auto t = std::filesystem::last_write_time(slotPath(i), ec);
            if (!ec && (best < 0 || t > bestTime)) { best = i; bestTime = t; }
        }
        return best;
    };
    auto openPauseMenu = [&](bool title = false) {   // title: the main menu over the demo
        opts.view3d = view3d;
        opts.camera = camera;
        opts.filter = filterIdx;
        opts.effects = modernFx;
        opts.reverb = cfg.reverbAmount;
        opts.volume = cfg.volume;
        opts.fullscreen = cfg.fullscreen;
        opts.rewind = rewindOn;
        opts.rumble = cfg.rumble;
        opts.widescreen = cfg.widescreen;
        opts.transitions = cfg.transitions;
        opts.spriteLimit = msx.vdp.spriteLimit;
        opts.grade = grade::fromName(cfg.colourGrade);
        opts.vignette = cfg.vignette;
        opts.background = cfg.background;
        opts.cleanSound = cfg.cleanSound;
        opts.runAhead = runAhead;
        opts.timer = cfg.timer;
        opts.assistPower = assists.power;
        opts.assistLives = assists.lives;
        opts.assistDynamite = assists.dynamite;
        syncControls();
        releaseInputs();
        rewinding = false;
        fast = false;
        opts.hasSaves = newestSlot() >= 0;
        if (title) pmenu.showTitle(); else pmenu.show();
    };
    auto applyOptions = [&]() {
        view3d = opts.view3d && texHD;
        if (camera != opts.camera) { camera = opts.camera; viewParams = view3dParams(cfg, camera); livingCam.primed = false; }
        filterIdx = opts.filter;
        if (filterIdx == FILTER_HD && !texHD) filterIdx = 0;
        if (modernFx != opts.effects) {
            modernFx = opts.effects;
            if (modernFx && !cfg.lighting && !cfg.livingCamera && !cfg.reverb && !cfg.particles && !cfg.screenShake)
                cfg.lighting = cfg.livingCamera = cfg.reverb = cfg.particles = cfg.screenShake = true;
            livingCam.primed = false;
        }
        if (cfg.rumble && !opts.rumble && pad) SDL_GameControllerRumble(pad, 0, 0, 0);   // stop any rumble now
        cfg.rumble = opts.rumble;
        bool shapeChanges = (cfg.widescreen != WIDE_OFF) != (opts.widescreen != WIDE_OFF);
        cfg.widescreen = opts.widescreen;
        if (shapeChanges) {
            // A window (not fullscreen) changes shape to match: same height, 16:9 or the picture's own width.
            Uint32 flags = SDL_GetWindowFlags(win);
            if (!(flags & (SDL_WINDOW_FULLSCREEN | SDL_WINDOW_FULLSCREEN_DESKTOP | SDL_WINDOW_MAXIMIZED))) {
                int w, h;
                SDL_GetWindowSize(win, &w, &h);
                SDL_SetWindowSize(win, opts.widescreen != WIDE_OFF ? h * 16 / 9 : h * VDP::FB_W / VDP::FB_H, h);
            }
        }
        cfg.reverbAmount = opts.reverb;
        audioFx.amount = cfg.reverbAmount / 100.0f;
        audioFx.enabled = modernFx && cfg.reverb;
        cfg.volume = opts.volume;
        msx.psg.volume = cfg.volume / 100.0f;
        if (cfg.fullscreen != opts.fullscreen) {
            cfg.fullscreen = opts.fullscreen;
            SDL_SetWindowFullscreen(win, cfg.fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
        }
        if (rewindOn != opts.rewind) {
            rewindOn = opts.rewind;
            if (rewindOn) rewinder.setCapacity(cfg.rewindSeconds * 60);
            else rewinder.setCapacity(1);
        }
        cfg.transitions = opts.transitions;
        cfg.vignette = opts.vignette;
        cfg.background = opts.background;
        msx.psg.clean = cfg.cleanSound = opts.cleanSound;
        cfg.runAhead = runAhead = opts.runAhead;
        cfg.timer = opts.timer;
        cfg.assistPower = assists.power = opts.assistPower;
        cfg.assistLives = assists.lives = opts.assistLives;
        cfg.assistDynamite = assists.dynamite = opts.assistDynamite;
        applyControls();
        if (cfg.colourGrade != grade::NAMES[opts.grade]) {
            cfg.colourGrade = grade::NAMES[opts.grade];
            grade::palette(opts.grade, VDP::BASE_PALETTE, msx.vdp.palette);
            msx.vdp.redraw();   // the picture behind the menu shows the new look
        }
        msx.vdp.spriteLimit = opts.spriteLimit;
        syncConfig();
    };
    auto startGame = [&](int level) {   // from the title: press the game's own number key
        opts.startLevel = level;
        menu.start(level);
        pmenu.open = false;
        releaseInputs();
    };
    auto menuInput = [&](PauseMenu::Key k) {
        PauseMenu::Result r = pmenu.input(k, opts);
        char msg[40];
        switch (r) {
        case PauseMenu::CHANGED: applyOptions(); break;
        case PauseMenu::SAVE:
            std::snprintf(msg, sizeof(msg), saveSlot(opts.slot) ? "SAVED TO SLOT %d" : "SAVE FAILED", opts.slot + 1);
            pmenu.status = msg;
            break;
        case PauseMenu::LOAD:
            if (loadSlot(opts.slot)) { pmenu.open = false; notify("Loaded slot " + std::to_string(opts.slot + 1)); }
            else pmenu.status = "SLOT IS EMPTY";
            break;
        case PauseMenu::RESET:
            msx.reset(); menu.reset(); rewinder.clear(); trans.cancel(); effectsReset(); timer.reset();
            pmenu.open = false;
            notify("Reset");
            break;
        case PauseMenu::CLEAR_TIMES: timer.clearBest(); pmenu.status = "BEST TIMES CLEARED"; break;
        case PauseMenu::START: startGame(opts.startLevel); break;
        case PauseMenu::CONTINUE: {
            int n = newestSlot();
            if (n < 0) pmenu.status = "NO SAVES YET";
            else if (loadSlot(n)) { opts.slot = n; pmenu.open = false; notify("Loaded slot " + std::to_string(n + 1)); }
            else pmenu.status = "LOAD FAILED";
            break;
        }
        case PauseMenu::DEMO: menu.watchDemo(); break;
        case PauseMenu::RESET_CONTROLS: resetControls(); pmenu.status = "DEFAULT CONTROLS"; break;
        case PauseMenu::QUIT: running = false; break;
        default: break;
        }
        if (!pmenu.open) saveSettings();
    };
    const double frameMs = 1000.0 / 59.922;
    Uint64 perfFreq = SDL_GetPerformanceFrequency();
    Uint64 nextFrame = SDL_GetPerformanceCounter();

    // --perf: every 2 seconds, append average time per phase to perf.log.
    std::ofstream perfOut;
    if (perfLog) perfOut.open(dir + "perf.log", std::ios::app);
    double perfAcc[4] = {0, 0, 0, 0};
    int perfLoops = 0, perfEmuFrames = 0, perfHitches = 0;
    double perfWorst = 0, perfWorstRender = 0;
    Uint64 perfPrevLoop = 0;
    Uint64 perfStart = SDL_GetPerformanceCounter();
    auto msSince = [&](Uint64 t) { return double(SDL_GetPerformanceCounter() - t) * 1000.0 / double(perfFreq); };

    while (running) {
        Uint64 tLoop = SDL_GetPerformanceCounter();
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            switch (ev.type) {
            case SDL_QUIT: running = false; break;
            case SDL_KEYDOWN:
            case SDL_KEYUP: {
                bool down = ev.type == SDL_KEYDOWN;
                SDL_Scancode sc = ev.key.keysym.scancode;
                if (pmenu.open) {   // the pause menu takes the whole keyboard
                    if (pmenu.capture >= 0) {   // binding a key
                        if (down && !ev.key.repeat) {
                            if (sc != SDL_SCANCODE_ESCAPE) bindKey(pmenu.capture, sc);
                            pmenu.capture = -1;
                        }
                        continue;
                    }
                    if (!down) continue;
                    if (pmenu.title() && !ev.key.repeat) {   // 1-5 start the game at a level, as in the game itself
                        int n = sc >= SDL_SCANCODE_1 && sc <= SDL_SCANCODE_5 ? sc - SDL_SCANCODE_1
                              : sc >= SDL_SCANCODE_KP_1 && sc <= SDL_SCANCODE_KP_5 ? sc - SDL_SCANCODE_KP_1 : -1;
                        if (n >= 0) { startGame(n); continue; }
                    }
                    if (sc == SDL_SCANCODE_UP) menuInput(PauseMenu::UP);
                    else if (sc == SDL_SCANCODE_DOWN) menuInput(PauseMenu::DOWN);
                    else if (sc == SDL_SCANCODE_LEFT) menuInput(PauseMenu::LEFT);
                    else if (sc == SDL_SCANCODE_RIGHT) menuInput(PauseMenu::RIGHT);
                    else if (!ev.key.repeat && (sc == SDL_SCANCODE_RETURN || sc == SDL_SCANCODE_KP_ENTER || sc == SDL_SCANCODE_SPACE))
                        menuInput(PauseMenu::OK);
                    else if (!ev.key.repeat && (sc == SDL_SCANCODE_ESCAPE || sc == SDL_SCANCODE_F1 ||
                                                sc == SDL_SCANCODE_PAUSE || sc == SDL_SCANCODE_BACKSPACE))
                        menuInput(PauseMenu::BACK);
                    continue;
                }
                if (sc == SDL_Scancode(cfg.keys[KEY_REWIND])) {   // hold to rewind
                    if (!ev.key.repeat) {
                        rewinding = down && rewindOn;
                        if (rewinding) releaseInputs();
                    }
                    continue;
                }
                if (down && !ev.key.repeat) {
                    // Esc opens the pause menu (the main menu while the demo plays).
                    if (sc == SDL_SCANCODE_F1 || sc == SDL_SCANCODE_PAUSE || sc == SDL_SCANCODE_ESCAPE) {
                        openPauseMenu(StartMenu::inDemo(msx) && cfg.startMenu);
                        continue;
                    }
                    bool alt = ev.key.keysym.mod & KMOD_ALT;
                    if (sc == SDL_SCANCODE_F11 || (alt && sc == SDL_SCANCODE_RETURN)) {
                        cfg.fullscreen = !cfg.fullscreen; syncConfig();
                        SDL_SetWindowFullscreen(win, cfg.fullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
                        continue;
                    }
                    if (sc == SDL_SCANCODE_F6) {
                        notify(saveSlot(opts.slot) ? "Saved to slot " + std::to_string(opts.slot + 1) : std::string("Save failed"));
                        continue;
                    }
                    if (sc == SDL_SCANCODE_F7) {
                        notify(loadSlot(opts.slot) ? "Loaded slot " + std::to_string(opts.slot + 1)
                                                   : "Slot " + std::to_string(opts.slot + 1) + " is empty");
                        continue;
                    }
                    if (sc == SDL_SCANCODE_F8) { msx.reset(); menu.reset(); effectsReset(); timer.reset(); notify("Reset"); continue; }
                    if (sc == SDL_SCANCODE_F5) {
                        if (!texHD) { notify("2.5D view not available"); continue; }
                        view3d = !view3d; syncConfig();
                        notify(view3d ? std::string("2.5D view on (camera: ") + view25d::CAMERAS[camera].name + ")"
                                      : "2.5D view off");
                        continue;
                    }
                    if (sc == SDL_SCANCODE_F3) {
                        if (!modernFx && !cfg.lighting && !cfg.livingCamera && !cfg.reverb && !cfg.particles && !cfg.screenShake)
                            cfg.lighting = cfg.livingCamera = cfg.reverb = cfg.particles = cfg.screenShake = true;   // all were off in hero.ini
                        modernFx = !modernFx; syncConfig();
                        audioFx.enabled = modernFx && cfg.reverb;
                        livingCam.primed = false;
                        notify(modernFx ? "Modern effects on (lighting, particles, living camera, reverb)" : "Modern effects off");
                        continue;
                    }
                    if (sc == SDL_SCANCODE_F4) {
                        camera = (camera + 1) % view25d::CAMERA_PRESETS;
                        viewParams = view3dParams(cfg, camera); syncConfig();
                        notify(std::string("2.5D camera: ") + view25d::CAMERAS[camera].name);
                        continue;
                    }
                    if (sc == SDL_SCANCODE_F9) {
                        msx.vdp.spriteLimit = !msx.vdp.spriteLimit; syncConfig();
                        notify(msx.vdp.spriteLimit ? "Sprite limit ON (original flicker)" : "Sprite limit OFF (no flicker)");
                        continue;
                    }
                    if (sc == SDL_SCANCODE_F10) { filterIdx = (filterIdx + 1) % FILTERS; if (filterIdx == FILTER_HD && !texHD) filterIdx = 0; syncConfig(); notify(std::string("Filter: ") + filters[filterIdx]); continue; }
                    if (sc == SDL_SCANCODE_F12) {
                        char name[64];
                        std::snprintf(name, sizeof(name), "screenshot_%05d.bmp", frame);
                        notify(saveBMP(msx.vdp.fb, dir + name) ? std::string("Saved ") + name : "Screenshot failed");
                        continue;
                    }
                }
                if (sc == SDL_SCANCODE_TAB) { fast = down; continue; }
                // Arrow keys are tracked separately so the gamepad can share them.
                int dirBit = sc == cfg.keys[KEY_UP] ? 1 : sc == cfg.keys[KEY_DOWN] ? 2 : sc == cfg.keys[KEY_LEFT] ? 4 : sc == cfg.keys[KEY_RIGHT] ? 8 : 0;
                if (dirBit) {
                    if (down) kbdDirs |= dirBit; else kbdDirs &= ~dirBit;
                    refreshDirections();
                    continue;
                }
                if (sc == cfg.keys[KEY_FIRE]) { msx.setKey(8, 0, down); continue; }   // fire is the MSX space bar
                for (const MsxKey& k : MSX_KEYS)
                    if (sc != SDL_SCANCODE_UNKNOWN && (k.sc == sc || k.alt == sc)) msx.setKey(k.row, k.bit, down);
                break;
            }
            case SDL_CONTROLLERDEVICEADDED:
                if (!pad) pad = SDL_GameControllerOpen(ev.cdevice.which);
                break;
            case SDL_CONTROLLERDEVICEREMOVED:
                if (pad && SDL_GameControllerFromInstanceID(ev.cdevice.which) == pad) {
                    SDL_GameControllerClose(pad);
                    pad = nullptr;
                    padDirs = 0; padButtonsJoy = 0;
                    refreshDirections();
                }
                break;
            case SDL_CONTROLLERBUTTONDOWN:
            case SDL_CONTROLLERBUTTONUP: {
                bool down = ev.type == SDL_CONTROLLERBUTTONDOWN;
                int b = ev.cbutton.button;
                if (pmenu.open) {
                    if (!down) break;
                    if (pmenu.capture >= 0) {   // binding a key: B or Back keeps the old one
                        if (b == SDL_CONTROLLER_BUTTON_B || b == SDL_CONTROLLER_BUTTON_BACK) pmenu.capture = -1;
                        break;
                    }
                    if (pmenu.title() && b == SDL_CONTROLLER_BUTTON_START) startGame(opts.startLevel);
                    else if (b == SDL_CONTROLLER_BUTTON_DPAD_UP) menuInput(PauseMenu::UP);
                    else if (b == SDL_CONTROLLER_BUTTON_DPAD_DOWN) menuInput(PauseMenu::DOWN);
                    else if (b == SDL_CONTROLLER_BUTTON_DPAD_LEFT) menuInput(PauseMenu::LEFT);
                    else if (b == SDL_CONTROLLER_BUTTON_DPAD_RIGHT) menuInput(PauseMenu::RIGHT);
                    else if (b == SDL_CONTROLLER_BUTTON_A) menuInput(PauseMenu::OK);
                    else if (b == SDL_CONTROLLER_BUTTON_B || b == SDL_CONTROLLER_BUTTON_START ||
                             b == SDL_CONTROLLER_BUTTON_BACK || b == SDL_CONTROLLER_BUTTON_GUIDE)
                        menuInput(PauseMenu::BACK);
                    break;
                }
                if (b == SDL_CONTROLLER_BUTTON_LEFTSHOULDER) {   // hold to rewind
                    rewinding = down && rewindOn;
                    if (rewinding) releaseInputs();
                    break;
                }
                // Guide always opens the pause menu; Start does during a game
                // (in the demo loop it still starts a game).
                if (down && (b == SDL_CONTROLLER_BUTTON_GUIDE ||
                             (b == SDL_CONTROLLER_BUTTON_START && !menu.visible && !StartMenu::inDemo(msx)))) {
                    openPauseMenu(StartMenu::inDemo(msx) && cfg.startMenu);
                    break;
                }
                int dirBit = b == SDL_CONTROLLER_BUTTON_DPAD_UP ? 1 : b == SDL_CONTROLLER_BUTTON_DPAD_DOWN ? 2 :
                             b == SDL_CONTROLLER_BUTTON_DPAD_LEFT ? 4 : b == SDL_CONTROLLER_BUTTON_DPAD_RIGHT ? 8 : 0;
                if (dirBit) {
                    if (down) padDirs |= dirBit; else padDirs &= ~dirBit;
                } else {
                    auto it = padButtonKeys.find(b);
                    if (it != padButtonKeys.end() && it->second) msx.setKey(it->second->row, it->second->bit, down);
                    int jb = !padFire[b] ? 0 : (b == SDL_CONTROLLER_BUTTON_A || b == SDL_CONTROLLER_BUTTON_Y) ? 0x10 :
                             (b == SDL_CONTROLLER_BUTTON_B || b == SDL_CONTROLLER_BUTTON_X) ? 0x20 : 0;
                    if (jb) { if (down) padButtonsJoy |= jb; else padButtonsJoy &= ~jb; }
                    if (b == SDL_CONTROLLER_BUTTON_RIGHTSHOULDER) fast = down;
                }
                refreshDirections();
                break;
            }
            case SDL_CONTROLLERAXISMOTION: {
                const int dead = 12000;
                int v = ev.caxis.value;
                if (ev.caxis.axis == SDL_CONTROLLER_AXIS_LEFTY) {
                    int zone = v < -dead ? -1 : v > dead ? 1 : 0;
                    if (pmenu.open && zone != stickZone && zone != 0)
                        menuInput(zone < 0 ? PauseMenu::UP : PauseMenu::DOWN);
                    stickZone = zone;
                }
                if (ev.caxis.axis == SDL_CONTROLLER_AXIS_LEFTX && pmenu.open) {
                    int zone = v < -dead ? -1 : v > dead ? 1 : 0;
                    if (zone != stickZoneX && zone != 0) menuInput(zone < 0 ? PauseMenu::LEFT : PauseMenu::RIGHT);
                    stickZoneX = zone;
                    break;
                }
                if (pmenu.open) break;
                if (ev.caxis.axis == SDL_CONTROLLER_AXIS_LEFTX) {
                    padDirs = (padDirs & ~(4 | 8)) | (v < -dead ? 4 : 0) | (v > dead ? 8 : 0);
                } else if (ev.caxis.axis == SDL_CONTROLLER_AXIS_LEFTY) {
                    padDirs = (padDirs & ~(1 | 2)) | (v < -dead ? 1 : 0) | (v > dead ? 2 : 0);
                } else break;
                refreshDirections();
                break;
            }
            default: break;
            }
        }

        // --input pause-menu keys run on displayed frames, since the game stops while the menu is open.
        for (const ScriptEvent& e : events)
            if (e.pcKey && (e.start == loops || e.end == loops)) {
                SDL_Event k{};
                k.type = e.start == loops ? SDL_KEYDOWN : SDL_KEYUP;
                k.key.keysym.scancode = SDL_Scancode(e.pcKey);
                SDL_PushEvent(&k);
            } else if (e.pauseAct >= 0 && e.start == loops) {
                if (e.pauseAct == 6) { if (!pmenu.open) openPauseMenu(); }
                else if (pmenu.open) menuInput(PauseMenu::Key(e.pauseAct));
            }
        loops++;
        bool emulated = false;
        bool rewindingNow = rewinding && rewindOn && !pmenu.open;
        if (rewindingNow) {
            // Step back two snapshots per displayed frame (2x speed); no sound.
            bool any = false;
            for (int i = 0; i < 2; i++) any |= rewinder.pop(msx);
            timer.taint();
            if (!any && !rewindEmptyShown) { notify("Rewind: no more history"); rewindEmptyShown = true; }
            trans.cancel();
            effectsReset();
            livingCam.primed = false;
        } else if (!paused && (!pmenu.open || pmenu.title())) {   // the demo plays on behind the main menu
            rewindEmptyShown = false;
            int runs = fast ? 4 : 1;
            for (int i = 0; i < runs; i++) {
                if (!events.empty()) applyScript(frame);   // --input also drives the window (testing)
                menu.frame(msx);
                msx.runFrame();
                helper.apply(msx, assists);
                timer.update(msx, assists.any());   // always timing; shown when the timer is on
                if (rewindOn) rewinder.push(msx);
                // Particles, shake and rumble follow the game frame by frame.
                fx::Hero stepHero = findHero(msx);
                watcher.observe(msx, stepHero);
                bool particlesOn = modernFx && cfg.particles;
                for (const events::Event& e : watcher.events) {
                    if (particlesOn) parts.spawn(e);
                    react(e);
                    blast.trigger(e);
                    if (e.type == events::Event::SCREEN_CHANGE && lastHero.visible) {
                        // Which edge the hero left by decides where the far layer moves.
                        int dx = lastHero.x < 40 ? -1 : lastHero.x > 232 ? 1 : 0;
                        int dy = dx ? 0 : lastHero.y < 50 ? -1 : 1;
                        bgPar.screenChange(dx, dy);
                    }
                }
                if (particlesOn) parts.step(msx.vdp.layer, msx.vdp.colorIndex);
                else parts.clear();
                shake = shake > 0.05f ? shake * 0.85f : 0.0f;
                blast.step();
                if (stepHero.visible) lastHero = stepHero;
                bgPar.update(stepHero.visible, stepHero.x, stepHero.y);
                frame++;
                perfEmuFrames++;
                if (audio && !fast && !msx.psg.samples.empty()) {
                    stereo.clear();
                    audioFx.process(msx.psg.samples.data(), int(msx.psg.samples.size()), stereo);
                    SDL_QueueAudio(audio, stereo.data(), Uint32(stereo.size() * sizeof(float)));
                }
                msx.psg.samples.clear();
            }
            aheadShown = false;
            if (runAhead && !fast) {
                // Run-ahead: show the frame after this one (so input shows up a frame sooner),
                // then put the machine back. Sound, events and rewind all come from the real frame.
                msx.psg.holdFilters();
                msx.saveState(aheadState);
                msx.runFrame();
                aheadHero = findHero(msx);
                msx.loadState(aheadState.data(), aheadState.size());   // the picture stays the ahead one
                msx.psg.restoreFilters();
                aheadShown = true;
            }
            emulated = true;
        }

        // ---- present
        Uint64 tRender = SDL_GetPerformanceCounter();
        fx::Hero hero = aheadShown ? aheadHero : findHero(msx);
        trans.enabled = cfg.transitions && !fast;
        if (emulated) trans.observe(msx.vdp.fb, hero);
        // The main menu comes up over the demo loop and goes once a game is under way.
        if (menu.visible && !pmenu.open) openPauseMenu(true);
        if (pmenu.title() && !menu.visible && !StartMenu::inDemo(msx)) pmenu.open = false;
        if (pmenu.open) {
            trans.cancel();
            pmenu.render(msx.vdp.fb, disp, opts, slots);
        } else {
            std::memcpy(disp, msx.vdp.fb, sizeof(disp));
        }
        bool overlay = pmenu.open;   // menus are drawn flat, without effects
        bool relief = view3d && texHD && !overlay;
        bool hd = relief || filterIdx == FILTER_HD;
        // Background layer: the open cave is left see-through so the far rock shows behind it.
        const bool bgOn = texBg && modernFx && cfg.background && !overlay;
        viewParams.clearBack = bgOn;
        auto isOpenCave = [&](int i) {
            int x = i % VDP::FB_W, y = i / VDP::FB_W;
            return x >= layout::PLAY.x && x < layout::PLAY.x + layout::PLAY.w && y >= layout::PLAY.y &&
                   y < layout::PLAY.y + layout::PLAY.h && msx.vdp.layer[i] == VDP::LAYER_BACKDROP && msx.vdp.colorIndex[i] <= 1;
        };
        if (relief) {
            viewParams.kx = view25d::CAMERAS[camera].kx;
            viewParams.ky = view25d::CAMERAS[camera].ky;
            if (modernFx && cfg.livingCamera) {
                if (emulated && !trans.active()) livingCam.update(hero, viewParams.kx, viewParams.ky);
                viewParams.kx = livingCam.kx;
                viewParams.ky = livingCam.ky;
            }
            if (filterIdx == FILTER_HD) {
                // Smooth the outlines first; the relief then follows the smoothed edges.
                upscale::scale(disp, VDP::FB_W, VDP::FB_H, smoothBuf.data(), ownerBuf.data());
                view25d::render(msx.vdp.fb, msx.vdp.layer, msx.vdp.colorIndex, VDP::FB_W, VDP::FB_H, hdBuf.data(),
                                viewParams, smoothBuf.data(), ownerBuf.data());
            } else {
                view25d::render(msx.vdp.fb, msx.vdp.layer, msx.vdp.colorIndex, VDP::FB_W, VDP::FB_H, hdBuf.data(), viewParams);
            }
        } else if (hd) {
            if (bgOn) {
                upscale::scale(disp, VDP::FB_W, VDP::FB_H, hdBuf.data(), ownerBuf.data());
                for (size_t i = 0; i < hdBuf.size(); i++)
                    if (isOpenCave(ownerBuf[i])) hdBuf[i] &= 0x00FFFFFFu;
            } else {
                upscale::scale(disp, VDP::FB_W, VDP::FB_H, hdBuf.data());
            }
        } else if (bgOn) {
            for (int i = 0; i < VDP::FB_W * VDP::FB_H; i++)
                if (isOpenCave(i)) disp[i] &= 0x00FFFFFFu;
        }
        bool lit = hd && lightingOk && modernFx && cfg.lighting && !overlay;
        if (lit) {
            frameLights.clear();
            spriteLights(msx, frame, frameLights);
            blast.add(frameLights);
            fx::build(msx.vdp.fb, msx.vdp.layer, msx.vdp.colorIndex, VDP::FB_W, VDP::FB_H, hero, fxSettings,
                      frameLights.data(), int(frameLights.size()));
        }
        if (!overlay && !rewindingNow)
            trans.process(hd ? hdBuf.data() : disp, hd ? upscale::FACTOR : 1, lit ? fx::mulMap() : nullptr,
                          lit ? fx::addMap() : nullptr);
        if (lit) {
            SDL_UpdateTexture(texMul, nullptr, fx::mulMap(), VDP::FB_W * 4);
            SDL_UpdateTexture(texAdd, nullptr, fx::addMap(), VDP::FB_W * 4);
        }
        if (hd) {
            SDL_UpdateTexture(texHD, nullptr, hdBuf.data(), HD_W * 4);
        } else {
            SDL_UpdateTexture(tex, nullptr, disp, VDP::FB_W * 4);
            bool smooth = filterIdx == 1 || filterIdx == 3;
            SDL_SetTextureScaleMode(tex, smooth ? SDL_ScaleModeLinear : SDL_ScaleModeNearest);
        }
        int ww, wh;
        SDL_GetRendererOutputSize(ren, &ww, &wh);
        double srcW = cfg.aspect43 ? VDP::FB_H * 4.0 / 3.0 : VDP::FB_W, srcH = VDP::FB_H;
        double sc = std::min(ww / srcW, wh / srcH);
        if (cfg.integerScale && sc >= 1.0) sc = std::floor(sc);
        SDL_Rect dst;
        dst.w = int(srcW * sc);
        dst.h = int(srcH * sc);
        dst.x = (ww - dst.w) / 2;
        dst.y = (wh - dst.h) / 2;
        // Widescreen fill: during play the play area is enlarged and the status bar
        // becomes a slim strip below it. Menus, the title and the demo keep the whole picture.
        const bool fill = cfg.widescreen == WIDE_FILL && !overlay && !StartMenu::inDemo(msx);
        layout::Wide lay;
        SDL_Rect play{};
        if (fill) {
            lay = layout::fit(ww, wh, cfg.integerScale && !hd);   // smooth (hd) pictures scale freely
            play = {lay.play.x, lay.play.y, lay.play.w, lay.play.h};
        }
        // Screen pixels per framebuffer pixel, for everything drawn over the play area.
        const double sx = fill ? lay.scale : double(dst.w) / VDP::FB_W, sy = fill ? lay.scale : double(dst.h) / VDP::FB_H;
        const SDL_Rect still = fill ? play : dst;   // where the picture sits, before any shake
        if (shake > 0.05f && !overlay && !rewindingNow) {
            // Jolt the picture a little; a new direction every frame.
            auto r = [&]() { shakeSeed = shakeSeed * 1664525u + 1013904223u; return (shakeSeed >> 8) / 8388608.0f - 1.0f; };
            int jx = int(r() * shake * sx), jy = int(r() * shake * sy);
            dst.x += jx;
            dst.y += jy;
            play.x += jx;
            play.y += jy;
        }
        // Framebuffer (0,0) on screen.
        const double ox = fill ? play.x - layout::PLAY.x * sx : dst.x, oy = fill ? play.y - layout::PLAY.y * sy : dst.y;
        SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
        SDL_RenderClear(ren);
        if (cfg.widescreen != WIDE_OFF && texAmb && (ww - still.w > 8 || (!fill && wh - still.h > 8))) {
            // Widescreen: the free space around the picture glows with a blurred,
            // dimmed copy of it, enlarged to cover the whole window.
            ambientGlow.update(disp);
            SDL_UpdateTexture(texAmb, nullptr, ambientGlow.image(), ambient::W * 4);
            double k = std::max(double(ww) / still.w, double(wh) / still.h) * 1.04;   // a little extra hides the edges
            SDL_Rect cover;
            cover.w = int(still.w * k);
            cover.h = int(still.h * k);
            cover.x = still.x + still.w / 2 - cover.w / 2;
            cover.y = still.y + still.h / 2 - cover.h / 2;
            SDL_RenderCopy(ren, texAmb, nullptr, &cover);
            // A soft shadow just outside the picture's sides, so it stands out from the glow.
            float edge = float(still.w) * 0.06f, top = float(still.y), bottom = float(still.y + still.h);
            SDL_Color dark{0, 0, 0, 170}, clear{0, 0, 0, 0};
            float lx = float(still.x), rx = float(still.x + still.w);
            SDL_Vertex v[8] = {
                {{lx - edge, top}, clear, {0, 0}}, {{lx, top}, dark, {0, 0}}, {{lx, bottom}, dark, {0, 0}}, {{lx - edge, bottom}, clear, {0, 0}},
                {{rx, top}, dark, {0, 0}}, {{rx + edge, top}, clear, {0, 0}}, {{rx + edge, bottom}, clear, {0, 0}}, {{rx, bottom}, dark, {0, 0}},
            };
            const int idx[12] = {0, 1, 2, 0, 2, 3, 4, 5, 6, 4, 6, 7};
            SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
            SDL_RenderGeometry(ren, nullptr, v, 8, idx, 12);
            // Behind the picture itself (seen while it shakes) and the status strip: plain black.
            SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
            SDL_RenderFillRect(ren, &still);
            if (fill) {
                SDL_Rect below{0, still.y + still.h, ww, wh - (still.y + still.h)};
                SDL_RenderFillRect(ren, &below);
            }
        }
        if (bgOn) {
            // The far rock: tiles of the generated texture, offset by the parallax, clipped to the play area.
            // In 2.5D it sits behind the cave floor, so the camera tilt moves it a little too.
            SDL_Rect pa{int(ox + layout::PLAY.x * sx), int(oy + layout::PLAY.y * sy), int(layout::PLAY.w * sx + 0.5), int(layout::PLAY.h * sy + 0.5)};
            const float depth = 10.0f;
            float offX = bgPar.x - (relief ? depth * viewParams.kx : 0.0f), offY = bgPar.y - (relief ? depth * viewParams.ky : 0.0f);
            const float S = float(background::SIZE);
            float mx = std::fmod(offX, S), my = std::fmod(offY, S);
            if (mx < 0) mx += S;
            if (my < 0) my += S;
            SDL_RenderSetClipRect(ren, &pa);
            for (int j = 0; j < 2; j++)
                for (int i = 0; i < 2; i++) {
                    SDL_FRect d{float(ox + (layout::PLAY.x + i * S - mx) * sx), float(oy + (layout::PLAY.y + j * S - my) * sy),
                                float(S * sx), float(S * sy)};
                    SDL_RenderCopyF(ren, texBg, nullptr, &d);
                }
            SDL_RenderSetClipRect(ren, nullptr);
        }
        SDL_SetTextureBlendMode(hd ? texHD : tex, bgOn ? SDL_BLENDMODE_BLEND : SDL_BLENDMODE_NONE);
        const int f = hd ? upscale::FACTOR : 1;   // texture pixels per framebuffer pixel
        if (fill) {
            SDL_Rect src{layout::PLAY.x * f, layout::PLAY.y * f, layout::PLAY.w * f, layout::PLAY.h * f};
            SDL_RenderCopy(ren, hd ? texHD : tex, &src, &play);
            for (const layout::Piece& p : lay.hud) {
                SDL_Rect s{p.src.x * f, p.src.y * f, p.src.w * f, p.src.h * f}, d{p.dst.x, p.dst.y, p.dst.w, p.dst.h};
                SDL_RenderCopy(ren, hd ? texHD : tex, &s, &d);
            }
        } else {
            SDL_RenderCopy(ren, hd ? texHD : tex, nullptr, &dst);
        }
        if (lit) {
            SDL_Rect src{layout::PLAY.x, layout::PLAY.y, layout::PLAY.w, layout::PLAY.h};
            SDL_RenderCopy(ren, texMul, fill ? &src : nullptr, fill ? &play : &dst);
            SDL_RenderCopy(ren, texAdd, fill ? &src : nullptr, fill ? &play : &dst);
        }
        if (!parts.empty() && !overlay && !rewindingNow && !trans.active() && texSoft) {
            // Particles: smoke (blended), debris (opaque), then light (added), as quads
            // mapped from framebuffer to screen; the 2.5D camera shift is in the quads.
            parts.quads(relief ? viewParams.kx : 0.0f, relief ? viewParams.ky : 0.0f, quads);
            vGlow.clear(); vSmoke.clear(); vSolid.clear();
            for (const particles::Quad& q : quads) {
                std::vector<SDL_Vertex>& v = q.kind == particles::GLOW ? vGlow : q.kind == particles::SMOKE ? vSmoke : vSolid;
                float half = q.kind == particles::GLOW ? q.size * 1.25f : q.size * 0.5f;
                float x0 = float(ox + (q.x - half) * sx), x1 = float(ox + (q.x + half) * sx);
                float y0 = float(oy + (q.y - half) * sy), y1 = float(oy + (q.y + half) * sy);
                SDL_Color c{q.r, q.g, q.b, q.a};
                v.push_back({{x0, y0}, c, {0, 0}});
                v.push_back({{x1, y0}, c, {1, 0}});
                v.push_back({{x1, y1}, c, {1, 1}});
                v.push_back({{x0, y1}, c, {0, 1}});
            }
            size_t most = std::max({vGlow.size(), vSmoke.size(), vSolid.size()}) / 4;
            while (quadIndex.size() < most * 6) {
                int b = int(quadIndex.size() / 6) * 4;
                for (int k : {0, 1, 2, 0, 2, 3}) quadIndex.push_back(b + k);
            }
            auto draw = [&](std::vector<SDL_Vertex>& v, SDL_Texture* t) {
                if (!v.empty()) SDL_RenderGeometry(ren, t, v.data(), int(v.size()), quadIndex.data(), int(v.size() / 4 * 6));
            };
            if (fill) SDL_RenderSetClipRect(ren, &play);   // keep them off the status strip
            SDL_SetTextureBlendMode(texSoft, SDL_BLENDMODE_BLEND);
            draw(vSmoke, texSoft);
            SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
            draw(vSolid, nullptr);
            SDL_SetTextureBlendMode(texSoft, SDL_BLENDMODE_ADD);
            draw(vGlow, texSoft);
            if (fill) SDL_RenderSetClipRect(ren, nullptr);
        }
        if (texVig && modernFx && cfg.vignette && !overlay) {
            SDL_Rect pa{int(ox + layout::PLAY.x * sx), int(oy + layout::PLAY.y * sy), int(layout::PLAY.w * sx + 0.5), int(layout::PLAY.h * sy + 0.5)};
            SDL_RenderCopy(ren, texVig, nullptr, &pa);
        }
        if (filterIdx == 2 || filterIdx == 3) {
            // Darken the lower part of every source line to imitate CRT scanlines.
            const SDL_Rect& area = fill ? play : dst;
            const int lines = fill ? layout::PLAY.h : VDP::FB_H;
            double lineH = double(area.h) / lines;
            if (lineH >= 2.0) {
                SDL_SetRenderDrawColor(ren, 0, 0, 0, filterIdx == 3 ? 110 : 80);
                int band = std::max(1, int(lineH / 3.0));
                std::vector<SDL_Rect> rects;
                rects.reserve(size_t(lines));
                for (int y = 0; y < lines; y++)
                    rects.push_back(SDL_Rect{area.x, area.y + int((y + 1) * lineH) - band, area.w, band});
                SDL_RenderFillRects(ren, rects.data(), int(rects.size()));
            }
        }
        if (cfg.timer && texTimer && !overlay && (timer.running || timer.splitShow > 0)) {
            // Speedrun timer, top right of the play area: this level's time, then the last split or the total.
            static uint32_t tb[VDP::FB_W * VDP::FB_H];
            ui::fillRect(tb, 0, 0, TIMER_W, TIMER_H, 0xB0101018);
            char l1[40], l2[48];
            std::snprintf(l1, sizeof(l1), "LEVEL %d  %s%s", timer.level, assist::Timer::format(timer.levelFrames).c_str(),
                          timer.tainted ? "*" : "");
            uint32_t c2 = 0xFFA0A0A0;
            if (timer.splitShow > 0) {
                if (timer.splitHadBest) {
                    double d = timer.splitDelta / 59.922;
                    std::snprintf(l2, sizeof(l2), "L%d %s %c%.2f", timer.splitLevel, assist::Timer::format(timer.splitFrames).c_str(),
                                  d < 0 ? '-' : '+', std::fabs(d));
                    c2 = d < 0 ? 0xFF60E080 : 0xFFFF7060;
                } else {
                    std::snprintf(l2, sizeof(l2), "L%d %s %s", timer.splitLevel, assist::Timer::format(timer.splitFrames).c_str(),
                                  timer.splitBest ? "BEST" : "");
                    c2 = timer.splitBest ? 0xFF60E080 : 0xFFA0A0A0;
                }
            } else {
                std::snprintf(l2, sizeof(l2), "TOTAL %s", assist::Timer::format(timer.totalFrames).c_str());
            }
            ui::drawText(tb, 3, 3, l1, 1, 0xFFFFFFFF);
            ui::drawText(tb, 3, 12, l2, 1, c2);
            SDL_UpdateTexture(texTimer, nullptr, tb, VDP::FB_W * 4);
            const double tx = layout::PLAY.x + layout::PLAY.w - TIMER_W - 3, ty = layout::PLAY.y + 3;
            SDL_Rect d{int(ox + tx * sx), int(oy + ty * sy), int(TIMER_W * sx + 0.5), int(TIMER_H * sy + 0.5)};
            SDL_RenderCopy(ren, texTimer, nullptr, &d);
        }
        if (paused) {
            SDL_SetRenderDrawColor(ren, 0, 0, 0, 120);
            SDL_RenderFillRect(ren, fill ? nullptr : &dst);
        }
        if (rewindingNow && texBadge) {
            // Badge in the top-left corner of the play area, with a bar showing the history left.
            auto toScreen = [&](double x, double y, double w, double h) {
                return SDL_Rect{int(ox + x * sx), int(oy + y * sy), std::max(1, int(w * sx)), std::max(1, int(h * sy))};
            };
            const double bx = 14, by = 14;
            SDL_Rect src{0, 0, BADGE_W, BADGE_H};
            SDL_Rect at = toScreen(bx, by, BADGE_W, BADGE_H);
            SDL_RenderCopy(ren, texBadge, &src, &at);
            double left = std::min(1.0, rewinder.frames() / double(cfg.rewindSeconds * 60));
            double barW = BADGE_W - 12;
            SDL_Rect track = toScreen(bx + 6, by + 12, barW, 1);
            SDL_Rect fill = toScreen(bx + 6, by + 12, barW * left, 1);
            SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
            SDL_SetRenderDrawColor(ren, 80, 80, 90, 255);
            SDL_RenderFillRect(ren, &track);
            SDL_SetRenderDrawColor(ren, 255, 208, 64, 255);
            SDL_RenderFillRect(ren, &fill);
        }
        if (windowShotFrame >= 0 && loops >= windowShotFrame) {
            // Debug: save exactly what the GPU drew this frame, then quit.
            std::vector<uint32_t> shot(size_t(ww) * wh);
            if (SDL_RenderReadPixels(ren, nullptr, SDL_PIXELFORMAT_ARGB8888, shot.data(), ww * 4) == 0)
                saveBMP(shot.data(), windowShotPath, ww, wh);
            windowShotFrame = -1;
            running = false;
        }
        Uint64 tPresent = SDL_GetPerformanceCounter();
        SDL_RenderPresent(ren);
        Uint64 tPace = SDL_GetPerformanceCounter();
        if (!osd.empty() && SDL_GetTicks() > osdUntil) { osd.clear(); SDL_SetWindowTitle(win, "H.E.R.O."); }

        // ---- pacing: audio-driven when possible, otherwise timer-driven
        // Frames are timed by the high-resolution clock at the MSX rate, so they
        // come out evenly spaced. The audio queue only nudges that rate (at most
        // 1%) to keep about 3 frames of sound buffered. (Waiting on the audio
        // queue directly made frames uneven: the sound card drains it in
        // ~12 ms chunks.)
        if (fast) {
            nextFrame = SDL_GetPerformanceCounter();
        } else {
            double interval = frameMs;
            bool catchUp = false;
            if (audio && !paused && (!pmenu.open || pmenu.title()) && !rewindingNow) {
                double bytesPerFrame = want.freq * 2 * sizeof(float) / 59.922;   // stereo floats as queued
                double queued = SDL_GetQueuedAudioSize(audio) / bytesPerFrame;
                interval *= 1.0 + std::clamp(0.004 * (queued - 3.0), -0.01, 0.01);
                catchUp = queued < 1.0;   // nearly empty (start-up, or after a stall): refill now
            }
            nextFrame += Uint64(interval * perfFreq / 1000.0);
            Uint64 now = SDL_GetPerformanceCounter();
            if (catchUp || now > nextFrame + Uint64(2 * frameMs * perfFreq / 1000.0)) {
                nextFrame = now;   // don't try to make up for a long stall
            } else {
                // Sleep most of the wait, then spin the last ~1.5 ms for precision.
                for (;;) {
                    now = SDL_GetPerformanceCounter();
                    if (now >= nextFrame) break;
                    double ms = double(nextFrame - now) * 1000.0 / double(perfFreq);
                    if (ms > 2.0) SDL_Delay(Uint32(ms - 1.5));
                    else SDL_Delay(0);
                }
            }
        }

        if (perfOut) {
            perfAcc[0] += double(tRender - tLoop) * 1000.0 / double(perfFreq);     // events + emulation
            perfAcc[1] += double(tPresent - tRender) * 1000.0 / double(perfFreq);  // upscale / 2.5D / upload
            perfAcc[2] += double(tPace - tPresent) * 1000.0 / double(perfFreq);    // present (vsync wait)
            perfAcc[3] += msSince(tPace);                                           // audio pacing wait
            if (perfPrevLoop) {
                double gap = double(tLoop - perfPrevLoop) * 1000.0 / double(perfFreq);   // time between frame starts
                perfWorst = std::max(perfWorst, gap);
                if (gap > 25.0) perfHitches++;
            }
            perfPrevLoop = tLoop;
            perfWorstRender = std::max(perfWorstRender, double(tPresent - tRender) * 1000.0 / double(perfFreq));
            perfLoops++;
            double elapsed = msSince(perfStart);
            if (elapsed >= 2000.0) {
                char line[256];
                std::snprintf(line, sizeof(line),
                              "%s fps=%.1f emu=%.1f/s | emulate %.2f  render %.2f (worst %.1f)  present %.2f  pace %.2f ms | worst gap %.1f ms, hitches>25ms %d | audio %u bytes\n",
                              relief ? (filterIdx == FILTER_HD ? "2.5D+hd" : "2.5D") : filters[filterIdx],
                              perfLoops * 1000.0 / elapsed, perfEmuFrames * 1000.0 / elapsed, perfAcc[0] / perfLoops,
                              perfAcc[1] / perfLoops, perfWorstRender, perfAcc[2] / perfLoops, perfAcc[3] / perfLoops, perfWorst, perfHitches,
                              audio ? SDL_GetQueuedAudioSize(audio) : 0u);
                perfOut << line << std::flush;
                perfAcc[0] = perfAcc[1] = perfAcc[2] = perfAcc[3] = 0;
                perfLoops = perfEmuFrames = perfHitches = 0;
                perfWorst = perfWorstRender = 0;
                perfStart = SDL_GetPerformanceCounter();
            }
        }
    }

    saveSettings();
    if (pad) SDL_GameControllerClose(pad);
    if (audio) SDL_CloseAudioDevice(audio);
    SDL_DestroyTexture(tex);
    if (texHD) SDL_DestroyTexture(texHD);
    if (texMul) SDL_DestroyTexture(texMul);
    if (texAdd) SDL_DestroyTexture(texAdd);
    if (texBadge) SDL_DestroyTexture(texBadge);
    if (texSoft) SDL_DestroyTexture(texSoft);
    if (texVig) SDL_DestroyTexture(texVig);
    if (texBg) SDL_DestroyTexture(texBg);
    if (texTimer) SDL_DestroyTexture(texTimer);
    if (texAmb) SDL_DestroyTexture(texAmb);
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
