// Small original 5x7 pixel font and drawing helpers for the runtime's own menus.
// All drawing is onto a VDP::FB_W x VDP::FB_H ARGB picture.
#pragma once
#include <cstdint>
#include "vdp.h"

namespace ui {

int textWidth(const char* s, int scale);
void drawText(uint32_t* dst, int x, int y, const char* s, int scale, uint32_t color);
void fillRect(uint32_t* dst, int x0, int y0, int x1, int y1, uint32_t color);
// Darken a rectangle (divide each channel by div, then lift blue a little).
void darken(uint32_t* dst, int x0, int y0, int x1, int y1, int div, int blueLift);
// One-pixel outline.
void frame(uint32_t* dst, int x0, int y0, int x1, int y1, uint32_t color);

}
