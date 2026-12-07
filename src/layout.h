// Widescreen layout: the play area as large as the screen allows (it is wider
// than 16:9 on its own), with the status bar's pieces rearranged into one slim
// strip below it. Everything shown is the game's live picture, only moved.
#pragma once
#include <vector>

namespace layout {

struct Rect { int x, y, w, h; };

// The play area in the framebuffer (without the border) and the status bar pieces.
constexpr Rect PLAY{8, 8, 256, 134};

struct Piece {
    Rect src;   // framebuffer pixels
    Rect dst;   // screen pixels
};

struct Wide {
    Rect play;              // screen rectangle of PLAY
    double scale = 1;       // screen pixels per framebuffer pixel in the play area
    std::vector<Piece> hud; // the status bar pieces, left to right
    Rect bounds;            // play area and strip together
};

// Fits the layout into a ww x wh screen. integer: whole-number scales (for the
// pixel-sharp filters).
Wide fit(int ww, int wh, bool integer);

}
