// 2.5D view: turns the flat MSX picture into lit, extruded relief.
//
// Built only from what the game draws each frame (the framebuffer plus the
// VDP's per-pixel layer info): no game graphics are stored or replaced.
#pragma once
#include <cstdint>

namespace view25d {

constexpr int FACTOR = 4;   // output is FACTOR times the framebuffer size

struct Params {
    // Heights, in source pixels, towards the viewer.
    float wallHeight = 6.0f;     // solid rock and walls
    float decoHeight = 2.0f;     // thin scenery (plants, edges of rock)
    float spriteFront = 4.5f;    // front face of the hero and enemies
    float spriteDepth = 2.0f;    // their thickness
    float hudHeight = 1.0f;      // status bar relief
    int hudFromRow = 142;        // framebuffer row where the status bar starts

    // Camera: how far (in source pixels) the front of a column moves per unit
    // of height. Positive kx shows left faces, positive ky shows top faces.
    float kx = 0.15f, ky = 0.30f;

    uint32_t backWall = 0xFF1E1E2A;   // tint for empty (black) cave background
    // With a background layer behind the picture: empty cave background comes out
    // see-through, its alpha only carrying the shade (ambient occlusion, shadows).
    bool clearBack = false;
    bool shadows = true;
};

struct CameraPreset { const char* name; float kx, ky; };
constexpr int CAMERA_PRESETS = 5;
extern const CameraPreset CAMERAS[CAMERA_PRESETS];

// fb, layer and colorIndex are w*h (the VDP framebuffer); out is
// (w*FACTOR) x (h*FACTOR) ARGB.
//
// Optional smoothing: smoothColor and owner come from upscale::scale() at the
// same FACTOR. With them, outlines follow the smoothed edges (each output-size
// sub-pixel belongs to the column owner names) and front faces use the
// smoothed, anti-aliased colours.
void render(const uint32_t* fb, const uint8_t* layer, const uint8_t* colorIndex, int w, int h,
            uint32_t* out, const Params& p,
            const uint32_t* smoothColor = nullptr, const int32_t* owner = nullptr);

}
