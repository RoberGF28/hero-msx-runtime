H.E.R.O. MSX runtime - Windows build
=====================================

This package does NOT contain the game. You need your own copy of the
H.E.R.O. MSX cartridge ROM.

1. Copy your ROM into this folder and name it  hero.rom
   (or drag the ROM file onto hero.exe).
2. Run hero.exe.

Main menu:  shown over the demo: start at level 1, 5, 9, 13 or PRO (or keys 1-5),
            continue from the newest save, load, settings pages, watch demo, quit.

Controls:   Arrow keys = move/fly    Space = fire    End = pause (MSX STOP)
Gamepad:    D-pad/stick = move   A/Y = fire   Start = start game   Back = pause
            Start (in game) or Guide = pause menu   LB (hold) = rewind
            Rumble on explosions, kills and deaths (turn off in the pause menu)

Hotkeys:    Esc, F1 or Pause = pause menu (4 save slots with thumbnails, video, audio and
            gameplay pages, reset, quit)
            Backspace (hold) rewind up to 10 seconds
            F6/F7 save/load the selected slot   F8 reset   F9 sprite flicker on/off
            F5 2.5D view (on by default)   F4 camera angle
            F3 modern effects (lighting with laser and blast flashes, particles, screen shake, living camera, reverb)
            F10 filter (hd default; "sharp" is the original look)   F11 or Alt+Enter fullscreen   F12 screenshot
            Tab (hold) fast forward

Widescreen: the window is 16:9 and the cave fills its width, with the status bar
            as a strip below. Pause menu or widescreen = glow / off in hero.ini
            for a glow at the sides or the classic shape.

Colour:     the pause menu (Video) picks a colour look: original, vivid, warm or film.
Extras:     Video page: soft vignette, and a faint rock background with parallax behind open cave.
Sound:      clean (band-limited, no aliasing whine) by default; Audio page or sound = original.
Run-ahead:  pause menu (Gameplay) or run_ahead = 1: the controls answer a frame sooner.
Assists:    pause menu (Gameplay): infinite power, lives or dynamite.
Timer:      pause menu (Gameplay) or timer = 1: time per level, best times in hero_times.txt.
Controls:   pause menu (Controls): change the keys and what each gamepad button does.

Settings are stored in hero.ini (created on first run); the pause menu
saves its changes there.

SDL2.dll is from the SDL project (https://libsdl.org), zlib license,
see SDL2-LICENSE.txt.
