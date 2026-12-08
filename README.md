# H.E.R.O. MSX runtime

A small, dedicated MSX1 runtime for Windows that plays your own copy of the
H.E.R.O. cartridge as a native program. It contains no game data and needs no
MSX BIOS: you supply the ROM file, and a small built-in replacement handles the
few system routines the game touches.

## Running

Put your cartridge ROM next to `hero.exe` as `hero.rom` (or set `rom = ...` in
`hero.ini`, or drag the ROM onto `hero.exe`), then start `bin\hero.exe`.
`SDL2.dll` must stay next to the exe.

## Main menu

While the game's demo loop plays, the runtime shows its main menu over it, with
the demo still running behind: **Start game** at the chosen **Level** (1, 5, 9,
13 or PRO; keys 1–5 start straight away), **Continue** from the newest save,
**Load game** from any of the four slots (with a thumbnail), the **Video**,
**Audio**, **Gameplay** and **Controls** pages, **Watch demo** and **Quit**.
Esc / B watches the demo; Esc brings the menu back. Gamepad: D-pad, A, and Start
to start. The menu only presses the game's own number keys to start a game. Turn
it off with `start_menu = 0` in `hero.ini`.

## Controls

| Action              | Keyboard          | Gamepad                 |
|---------------------|-------------------|-------------------------|
| Start game          | 1                 | Start                   |
| Move / fly          | Arrow keys        | D-pad / left stick      |
| Fire                | Space             | A, B, X, Y              |
| Pause (in-game)     | End (MSX STOP)    | Back                    |
| Pause menu          | Esc, F1 or Pause  | Start (in game), Guide  |
| Rewind (hold)       | Backspace         | LB                      |

Every other PC key is passed to the MSX keyboard (letters, digits, F2–F5,
Enter, Shift, Ctrl...). Esc opens the pause menu (the main menu during the demo).

The pause menu's **Controls** page changes them: pick a row, press Enter, then the new
key (Esc keeps the old one; a key already in use swaps places). Each gamepad face
button can be FIRE, nothing, or an MSX key. They are saved in `hero.ini` as
`key_up`, `key_down`, `key_left`, `key_right`, `key_fire`, `key_rewind` and
`pad_a`, `pad_b`, `pad_x`, `pad_y`.

## Hotkeys

| Key         | Function                                             |
|-------------|------------------------------------------------------|
| F3          | Modern effects on / off (lighting, particles, shake, living camera, reverb) |
| F4          | 2.5D view: next camera angle (default: above-left)   |
| F5          | 2.5D view on / off (on by default)                   |
| Esc, F1, Pause | Pause menu: settings, save slots, reset, quit     |
| F6 / F7     | Save / load the selected slot (slot 1: `hero.state`) |
| F8          | Reset                                                |
| F9          | Toggle the original 4-sprites-per-line limit         |
| F10         | Cycle filter: hd (default), sharp, smooth, scanlines, crt |
| F11, Alt+Enter | Fullscreen                                        |
| F12         | Screenshot (BMP)                                     |
| Tab (hold), RB | Fast forward                                      |
| Backspace (hold), LB | Rewind up to 10 seconds                     |

The `hd` filter (the default) scales the picture 4x with an edge-smoothing pixel-art
upscaler: diagonal staircases become smooth, anti-aliased edges, while straight
edges, rectangle corners and single dots stay crisp.

## 2.5D view (F5, on by default)

Turns the flat picture into lit relief, built live from what the game draws
each frame (no game graphics are stored or replaced). Solid rock stands out
from the cave background, thin scenery stays low, crevices are recessed, and
the hero and enemies float in front as slabs. Walls cast shadows and darken
the background around them. F4 cycles the camera: above-left, above,
above-right, low, steep. The default is 2.5D with the above-left camera and the
`hd` filter, for a more modern look: it shows both the lit top faces of the
ledges you land on and the left faces of walls. Press F5 for the flat picture
and F10 to pick the "sharp" filter for the original look. The menus are
always shown flat.

The filter still applies in 2.5D: with `hd` (the default) the relief follows
the smoothed outlines and uses the smoothed colours; any other filter gives
blocky, pixel-exact relief.

## Clean sound

The sound chip is emulated at its own rate (about 112 kHz) and averaged down to
44.1 kHz. In the default **clean** mode a 4th-order low-pass runs first, so the
sharp square-wave edges no longer fold back into the audible range as a thin,
metallic whine (about 9 times less energy above 16 kHz). Pick **original** in the
pause menu (Audio → Sound) or with `sound = original` for the raw output.

## Colour looks

The pause menu (Video → Colour) or `colour_grade` in `hero.ini` picks a look for
the 16 colours: **original** (the chip's own palette), **vivid** (richer colour and
contrast), **warm** (a lamp-lit cave) or **film** (softer colour, cool shadows, warm
highlights). It works with every filter and the 2.5D view.

## Modern effects (F3, on by default)

- **Lighting**: red rock gives off a warm glow onto the cave around it, the
  hero carries a soft lamp, the laser beam throws a red glow, a lit fuse flickers
  and a dynamite blast floods the walls with orange light that fades out. Bright
  pixels bloom. Drawn on top of the hd
  filter and the 2.5D view (the classic filters stay untouched), using GPU
  blending.
- **Living camera**: in 2.5D the camera angle eases towards the hero, so the
  depth shifts as you fly around.
- **Cave reverb**: the sound is now stereo, with a gentle low-pass that softens
  the harsh square-wave edges and a cave-like reverb.
- **Particles**: dynamite throws sparks, a lingering fireball and smoke, and the
  rock it destroys crumbles into rubble that tumbles and settles on the ground.
  Enemies shot with the laser break apart, the laser sparks where it meets rock,
  dying gives a short burst, and red rock now and then lets an ember drift up.
- **Screen shake**: explosions, kills and deaths give the picture a short jolt.
- **Vignette**: the corners of the play area darken softly, to draw the eye in.
- **Background depth layer**: a distant rock face, generated from noise, shows
  through the open cave. It drifts slower than the play area as the hero moves and
  shifts a third of a screen at every screen change (parallax).

F3 switches all of these on or off together; each also has its own setting.

**Rumble**: a gamepad that supports it rumbles on explosions, enemy hits and
kills, and deaths (`rumble = 0` or the pause menu turns it off).

The particles are made from what the game draws at that moment (the rock and
enemy pieces are their own pixels), so nothing from the game is stored.

## Widescreen 16:9 (on by default)

The game only ever draws one screen of 256×192 pixels, but its play area on its
own (the cave, without the status bar) is wider than 16:9. Three modes, set with
`widescreen` in `hero.ini` or in the pause menu:

- **fill** (default): during play the cave is scaled up to fill the width of a
  16:9 screen (about 93% of the screen is gameplay), and the status bar is
  rearranged into one slim strip below it: level, lives, power, dynamite and
  score side by side. Everything shown is the game's live picture, only moved.
  Menus, the title and the demo keep the whole picture.
- **glow**: the game stays at its own shape, and the sides glow with a soft,
  blurred, dimmed copy of the live picture.
- **off**: the classic shape with black bars.

The window opens at 16:9 unless widescreen is off.

## Screen transitions

When the hero leaves a screen, the runtime holds the last picture while the
game redraws the next room, then slides the new room in from the side the hero
left by, as soon as the room is drawn (a tenth of a second). Deaths, dynamite flashes and fast
forward don't trigger it. Turn it off with `transitions = 0`.

## Rewind (hold Backspace or LB)

The runtime keeps the last 10 seconds of play (`rewind_seconds`, 1-60) and
steps back through them at double speed while the key is held. Release it to
carry on from that moment. Turn it off with `rewind = 0` or in the pause menu.

## Run-ahead

With run-ahead on (pause menu → Gameplay, or `run_ahead = 1`), each frame the game
runs once for real (sound, effects and rewind come from it) and once more, silently,
from a snapshot, and you see that second frame. The controls answer one frame
sooner; the game itself plays exactly the same. It costs a second emulated frame
per frame, so it is off by default.

## Assists and speedrun timer

The pause menu's Gameplay page has three assists: **infinite power**, **infinite
lives** and **infinite dynamite** (`assist_power`, `assist_lives`, `assist_dynamite`).
They watch the counters the game keeps in RAM and give back what the game just took:
the slow power drain, a life when the hero returns, a stick when one is placed. The
end-of-level bonus count still runs as normal.

The **timer** (`timer = 1`) shows the current level's time and the total in the top
right corner, and when a level is done, its time against your best (green when
faster). Best times per level are kept in `hero_times.txt`; a level only counts when
it was played from its start without assists, rewind or loading a save (a `*` marks
one that won't count). Clear them from the same page.

## Pause menu (Esc, F1, Pause, or Start / Guide on a gamepad)

Arrows or the d-pad move, Enter / A changes or confirms, Esc / B goes back. The menu has:

- **Four save slots**, each shown with a thumbnail of the moment it was saved.
  F6 / F7 save and load whichever slot is selected here.
- **Video**: 2.5D view, camera, filter, widescreen, fullscreen, colour, effects,
  vignette, background, transitions,
  sprite limit.
- **Audio**: sound (clean / original), volume, reverb, rumble.
- **Gameplay**: rewind, run-ahead, timer, infinite power / lives / dynamite, clear best times.
- **Controls**: keyboard keys and gamepad buttons.
- **Reset game** and **Quit**.

Changes apply right away and are saved to `hero.ini` when the menu closes (the F-key
toggles are saved too, when you quit).

## Settings (`hero.ini`)

Created on first run. Options: window `scale`, `fullscreen`, `filter`,
`integer_scale`, `aspect_4_3`, `widescreen`, `sprite_limit`, `volume`, `view_3d`,
`view_3d_camera` (0-4), `view_3d_depth` (wall height in pixels, 1-16),
`view_3d_shadows`, `lighting`, `living_camera`, `reverb`, `reverb_amount`
(0-100), `transitions`, `rewind`, `rewind_seconds` (1-60), `particles`,
`screen_shake`, `rumble`, `effects` (the F3 switch), `colour_grade` (original, vivid,
warm, film), `vignette`, `background`, `sound` (clean or original), `run_ahead`, `assist_power`, `assist_lives`,
`assist_dynamite`, `timer`, and gamepad button →
MSX key mappings (`pad_a`, `pad_b`, `pad_x`, `pad_y`, `pad_start`, `pad_back`).

## Building

Needs the WinLibs MinGW-w64 GCC toolchain (`winget install BrechtSanders.WinLibs.POSIX.UCRT`).
The SDL2 MinGW package is downloaded into `third_party\` automatically on the first build.
No ROM is included in this repository; supply your own.

    powershell -ExecutionPolicy Bypass -File build.ps1

## Debug options

    hero.exe --headless <frames> [--shot out.bmp | --shot-every N --shot prefix] [--hd-shot out.bmp] [--3d-shot out.bmp --3d-camera 0-4 [--3d-sharp]]
             [--input "1@200-206;RIGHT@300-420"] [--wav out.wav] [--trace N] [--dump-sprites]
             [--shot-from N] [--trace-hero] [--trace-sprites] [--trace-events] [--watch C15B,C031]
             [--rewind-test N] [--menu-shot out.bmp]
    hero.exe [--input "..."] --window-shot N out.bmp   (windowed: save the rendered frame N, then quit;
             K_<key> presses a PC key, e.g. K_Z or K_Left;
             --input also takes P_OPEN, P_UP, P_DOWN, P_LEFT, P_RIGHT, P_OK, P_BACK for the pause menu)
    hero.exe --perf        (windowed; logs frame timings to perf.log every 2 s)

## Source layout

- `src/z80.*` – Z80 CPU
- `src/vdp.*` – TMS9918A video chip (all four modes, sprites, collision)
- `src/psg.*` – AY-3-8910 sound chip (with an optional band-limiting low-pass)
- `src/msx.*` – machine: slots, RAM, keyboard PPI, replacement BIOS, save states
- `src/main.cpp` – SDL2 front-end: window, filters, audio, input, config
- `src/upscale.cpp` – edge-smoothing 4x upscaler used by the `hd` filter
- `src/view25d.cpp` – 2.5D relief view: height map, lighting, oblique ray casting
- `src/fx.cpp` – lighting maps: red rock glow, hero lamp, bloom
- `src/audiofx.cpp` – stereo cave reverb and low-pass
- `src/transition.cpp` – slide between screens
- `src/rewind.cpp` – ring buffer of snapshots for rewind
- `src/pausemenu.cpp` – the main menu and pause menu, their pages, save slots with thumbnails
- `src/menu.cpp` – starts a game from the main menu (presses the game's own number keys)
- `src/ui.cpp` – the runtime's own pixel font and drawing helpers
- `src/events.cpp` – spots explosions, kills, deaths and laser hits in the running game
- `src/particles.cpp` – sparks, smoke, rubble and embers
- `src/ambient.cpp` – the blurred glow that fills the sides in widescreen
- `src/layout.cpp` – the widescreen fill layout (enlarged play area, status bar strip)
- `src/grade.cpp` – colour looks for the 16-colour palette and the vignette mask
- `src/background.cpp` – the generated far rock layer and its parallax
- `src/assist.cpp` – assists (power, lives, dynamite) and the speedrun timer
