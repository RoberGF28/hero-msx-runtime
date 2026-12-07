#include "layout.h"
#include <algorithm>
#include <cmath>

namespace layout {

namespace {
// Status bar pieces (framebuffer pixels), in the order they go into the strip.
// Each box is generous: lives, dynamite and the score grow sideways as they change.
const Rect PIECES[] = {
    {72, 175, 64, 11},    // LEVEL and its number
    {72, 159, 64, 16},    // lives
    {72, 151, 128, 8},    // POWER and its bar
    {136, 159, 64, 16},   // dynamite
    {136, 175, 64, 11},   // score (right-aligned)
};
constexpr int STRIP_H = 16;          // tallest piece
constexpr int GAP = 12;              // between pieces, framebuffer pixels
constexpr int STRIP_GAP = 3;         // between the play area and the strip
constexpr double STRIP_SCALE = 0.55; // the strip is drawn smaller than the play area
}

Wide fit(int ww, int wh, bool integer) {
    int stripW = GAP * (int(sizeof(PIECES) / sizeof(PIECES[0])) - 1);
    for (const Rect& p : PIECES) stripW += p.w;

    // The play area fills the width, or the height left over by the strip.
    double s = std::min(double(ww) / PLAY.w, wh / (PLAY.h + (STRIP_GAP + STRIP_H) * STRIP_SCALE));
    double t = std::min(s * STRIP_SCALE, double(ww) / stripW);
    if (integer && s >= 1) {
        s = std::floor(s);
        t = std::max(1.0, std::floor(t));
    }

    Wide w;
    w.scale = s;
    int playW = int(PLAY.w * s), playH = int(PLAY.h * s);
    int stripGap = int(STRIP_GAP * t), stripH = int(STRIP_H * t);
    int totalH = playH + stripGap + stripH;
    int y0 = (wh - totalH) / 2;
    w.play = {(ww - playW) / 2, y0, playW, playH};

    int x = (ww - int(stripW * t)) / 2, top = y0 + playH + stripGap;
    for (const Rect& p : PIECES) {
        int dy = int((STRIP_H - p.h) * t / 2);
        w.hud.push_back({p, {x, top + dy, int(p.w * t), int(p.h * t)}});
        x += int((p.w + GAP) * t);
    }
    w.bounds = {std::min(w.play.x, (ww - int(stripW * t)) / 2), y0, std::max(playW, int(stripW * t)), totalH};
    return w;
}

}
