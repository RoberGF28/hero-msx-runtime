// Modern lighting effects applied on top of the 4x picture (hd filter / 2.5D view):
// a warm glow around red rock, a soft lamp that follows the hero, and bloom on
// bright pixels. Built each frame from what the game draws.
//
// The result is two small maps at framebuffer resolution, meant to be stretched
// (bilinear) over the picture:
//   out = picture * mulMap + addMap
// The front-end does this on the GPU with multiply and add blending; apply()
// does the same on the CPU (used for headless screenshots).
#pragma once
#include <cstdint>

namespace fx {

struct Settings {
    float ambient = 0.86f;     // brightness away from lights
    float redGlow = 0.55f;     // glow strength of red rock
    float lamp = 0.45f;        // hero lamp strength
    float lampRadius = 60.0f;  // in source pixels
    float haze = 0.24f;        // how much light shows as coloured haze (also on black)
    float bloom = 0.30f;       // bloom strength on bright pixels
};

struct Hero {
    bool visible = false;
    float x = 0, y = 0;        // centre, in framebuffer pixels
};

// A light the front-end adds this frame (laser beam, dynamite fuse, blast).
struct Light {
    float x = 0, y = 0;        // centre, in framebuffer pixels
    float radius = 30.0f;
    float r = 1, g = 1, b = 1;
    float strength = 0.5f;     // like Settings::lamp
};

// Builds this frame's maps from the framebuffer (w*h) and VDP layer info.
void build(const uint32_t* fb, const uint8_t* layer, const uint8_t* colorIndex, int w, int h, const Hero& hero,
           const Settings& s, const Light* lights = nullptr, int lightCount = 0);

// The maps from the last build(), w*h ARGB8888 (alpha 255).
uint32_t* mulMap();
uint32_t* addMap();

// CPU version of the GPU blend, for an image `factor` times the framebuffer size.
void apply(uint32_t* img, int factor);

}
