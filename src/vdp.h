// TMS9918A video display processor
#pragma once
#include <cstdint>

struct VDPState {
    uint8_t vram[0x4000];
    uint8_t reg[8];
    uint8_t status;
    uint8_t latch;        // first byte of a control-port pair
    uint8_t latchFull;
    uint8_t readBuf;
    uint16_t addr;
};

class VDP {
public:
    static const int W = 256, H = 192;
    static const int BORDER_X = 8, BORDER_Y = 8;
    static const int FB_W = W + 2 * BORDER_X, FB_H = H + 2 * BORDER_Y;
    static const int LINES = 262;            // NTSC

    VDP();
    void reset();

    uint8_t readData();
    void writeData(uint8_t v);
    uint8_t readStatus();
    void writeCtrl(uint8_t v);

    // Called once per scanline (0..LINES-1). Renders visible lines and
    // raises the frame interrupt at the end of the active area.
    void scanline(int line);
    bool irq() const { return (s.status & 0x80) && (s.reg[1] & 0x20); }

    // Redraw the whole picture from the current VRAM and registers without
    // changing the status register (used after restoring a snapshot).
    void redraw();

    // Direct VRAM helpers for BIOS HLE
    void writeReg(int r, uint8_t v);
    void pokeVram(uint16_t a, uint8_t v) { s.vram[a & 0x3FFF] = v; }
    uint8_t peekVram(uint16_t a) const { return s.vram[a & 0x3FFF]; }
    void setAddr(uint16_t a, bool write);

    uint32_t fb[FB_W * FB_H];   // ARGB8888 framebuffer incl. border

    // Where each framebuffer pixel came from, for the 2.5D view.
    enum Layer : uint8_t { LAYER_BACKDROP = 0, LAYER_TILE = 1, LAYER_SPRITE = 2 };
    uint8_t layer[FB_W * FB_H];
    uint8_t colorIndex[FB_W * FB_H];   // palette index 1..15 (backdrop colour where transparent)
    bool spriteLimit = true;    // emulate the 4-sprites-per-line limit
    // The 16 colours as drawn (ARGB); the front-end may grade them. BASE_PALETTE is the chip's own.
    static const uint32_t BASE_PALETTE[16];
    uint32_t palette[16];
    VDPState s;

private:
    void renderLine(int y);
    void renderSprites(int y, uint8_t* line, uint8_t* src, bool collideOnly);
};
