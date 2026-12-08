#include "vdp.h"
#include <cstring>

// TMS9918A palette (ARGB)
const uint32_t VDP::BASE_PALETTE[16] = {
    0xFF000000, 0xFF000000, 0xFF21C842, 0xFF5EDC78, 0xFF5455ED, 0xFF7D76FC, 0xFFD4524D, 0xFF42EBF5,
    0xFFFC5554, 0xFFFF7978, 0xFFD4C154, 0xFFE6CE80, 0xFF21B03B, 0xFFC95BBA, 0xFFCCCCCC, 0xFFFFFFFF,
};

static const uint8_t REG_MASK[8] = {0x03, 0xFF, 0x0F, 0xFF, 0x07, 0x7F, 0x07, 0xFF};

VDP::VDP() {
    std::memcpy(palette, BASE_PALETTE, sizeof(palette));
    reset();
}

void VDP::reset() {
    std::memset(&s, 0, sizeof(s));
    std::memset(fb, 0, sizeof(fb));
    std::memset(layer, 0, sizeof(layer));
    std::memset(colorIndex, 0, sizeof(colorIndex));
}

void VDP::writeReg(int r, uint8_t v) { s.reg[r & 7] = v & REG_MASK[r & 7]; }

void VDP::setAddr(uint16_t a, bool write) {
    s.addr = a & 0x3FFF;
    s.latchFull = 0;
    if (!write) {
        s.readBuf = s.vram[s.addr];
        s.addr = (s.addr + 1) & 0x3FFF;
    }
}

uint8_t VDP::readData() {
    s.latchFull = 0;
    uint8_t v = s.readBuf;
    s.readBuf = s.vram[s.addr];
    s.addr = (s.addr + 1) & 0x3FFF;
    return v;
}

void VDP::writeData(uint8_t v) {
    s.latchFull = 0;
    s.vram[s.addr] = v;
    s.readBuf = v;
    s.addr = (s.addr + 1) & 0x3FFF;
}

uint8_t VDP::readStatus() {
    uint8_t v = s.status;
    s.status &= 0x1F;
    s.latchFull = 0;
    return v;
}

void VDP::writeCtrl(uint8_t v) {
    if (!s.latchFull) {
        s.latch = v;
        s.latchFull = 1;
        s.addr = (s.addr & 0x3F00) | v;
        return;
    }
    s.latchFull = 0;
    if (v & 0x80) {
        writeReg(v & 7, s.latch);
    } else {
        setAddr(uint16_t(((v & 0x3F) << 8) | s.latch), (v & 0x40) != 0);
    }
}

void VDP::redraw() {
    uint8_t status = s.status;
    for (int y = 0; y < H; y++) renderLine(y);
    s.status = status;
}

void VDP::scanline(int line) {
    if (line < H) renderLine(line);
    if (line == H) s.status |= 0x80;   // frame interrupt flag
}

void VDP::renderSprites(int y, uint8_t* line, uint8_t* src, bool collideOnly) {
    const uint8_t* vr = s.vram;
    uint16_t sat = uint16_t(s.reg[5] << 7);
    uint16_t spg = uint16_t(s.reg[6] << 11);
    bool big = s.reg[1] & 0x02;
    bool mag = s.reg[1] & 0x01;
    int size = (big ? 16 : 8) * (mag ? 2 : 1);

    uint8_t owner[W + 64];
    std::memset(owner, 0, sizeof(owner));
    int count = 0;
    int n;
    for (n = 0; n < 32; n++) {
        const uint8_t* a = vr + ((sat + n * 4) & 0x3FFF);
        int sy = a[0];
        if (sy == 0xD0) break;
        if (sy > 0xD0) sy -= 256;
        int dy = y - (sy + 1);
        if (dy < 0 || dy >= size) continue;
        count++;
        if (count == 5) {
            if (!(s.status & 0x40)) s.status = (s.status & 0xE0) | 0x40 | n;
            if (spriteLimit) break;
        }
        int sx = a[1];
        if (a[3] & 0x80) sx -= 32;
        uint8_t color = a[3] & 0x0F;
        int pat = a[2];
        if (big) pat &= 0xFC;
        int row = mag ? dy >> 1 : dy;
        uint16_t pa = uint16_t(spg + pat * 8 + row);
        uint16_t bits = uint16_t(vr[pa & 0x3FFF] << 8);
        if (big) bits |= vr[(pa + 16) & 0x3FFF];
        int w = big ? 16 : 8;
        for (int i = 0; i < w; i++) {
            if (!(bits & (0x8000 >> i))) continue;
            for (int m = 0; m < (mag ? 2 : 1); m++) {
                int px = sx + i * (mag ? 2 : 1) + m;
                if (px < 0 || px >= W) continue;
                if (owner[px]) { s.status |= 0x20; continue; }
                owner[px] = 1;
                if (!collideOnly && color) line[px] = color, src[px] = LAYER_SPRITE;
            }
        }
    }
    if (!(s.status & 0x40)) s.status = (s.status & 0xE0) | (n < 32 ? n : 31);
}

void VDP::renderLine(int y) {
    const uint8_t* vr = s.vram;
    uint8_t bd = s.reg[7] & 0x0F;
    uint8_t line[W];
    uint8_t src[W];
    std::memset(src, LAYER_BACKDROP, sizeof(src));
    std::memset(line, 0, sizeof(line));

    bool enabled = s.reg[1] & 0x40;
    bool m1 = s.reg[1] & 0x10, m2 = s.reg[1] & 0x08, m3 = s.reg[0] & 0x02;

    if (enabled) {
        uint16_t nt = uint16_t((s.reg[2] & 0x0F) << 10);
        if (m1) {
            // Text mode: 40x24, 6-pixel wide characters, 8 pixel side margins
            uint8_t fg = s.reg[7] >> 4;
            uint16_t pg = uint16_t((s.reg[4] & 7) << 11);
            for (int i = 0; i < 8; i++) line[i] = 0, line[W - 8 + i] = 0;
            for (int c = 0; c < 40; c++) {
                uint8_t name = vr[(nt + (y >> 3) * 40 + c) & 0x3FFF];
                uint8_t p = vr[(pg + name * 8 + (y & 7)) & 0x3FFF];
                for (int b = 0; b < 6; b++) line[8 + c * 6 + b] = (p & (0x80 >> b)) ? fg : bd;
            }
        } else if (m2) {
            // Multicolor
            uint16_t pg = uint16_t((s.reg[4] & 7) << 11);
            for (int c = 0; c < 32; c++) {
                uint8_t name = vr[(nt + (y >> 3) * 32 + c) & 0x3FFF];
                uint8_t p = vr[(pg + name * 8 + ((y >> 3) & 3) * 2 + ((y >> 2) & 1)) & 0x3FFF];
                for (int b = 0; b < 8; b++) line[c * 8 + b] = (b < 4) ? (p >> 4) : (p & 0x0F);
            }
        } else {
            for (int c = 0; c < 32; c++) {
                uint8_t name = vr[(nt + (y >> 3) * 32 + c) & 0x3FFF];
                uint8_t p, col;
                if (m3) {
                    // Graphics II
                    int idx = ((y >> 6) << 8) | name;
                    uint16_t pa = uint16_t(((s.reg[4] & 4) << 11) | ((idx & (((s.reg[4] & 3) << 8) | 0xFF)) << 3) | (y & 7));
                    uint16_t ca = uint16_t(((s.reg[3] & 0x80) << 6) | ((idx & (((s.reg[3] & 0x7F) << 3) | 7)) << 3) | (y & 7));
                    p = vr[pa & 0x3FFF];
                    col = vr[ca & 0x3FFF];
                } else {
                    // Graphics I
                    p = vr[(((s.reg[4] & 7) << 11) + name * 8 + (y & 7)) & 0x3FFF];
                    col = vr[((s.reg[3] << 6) + (name >> 3)) & 0x3FFF];
                }
                uint8_t fg = col >> 4, bg = col & 0x0F;
                for (int b = 0; b < 8; b++) line[c * 8 + b] = (p & (0x80 >> b)) ? fg : bg;
            }
        }
        std::memset(src, LAYER_TILE, sizeof(src));
        if (!m1) renderSprites(y, line, src, false);
    }

    uint32_t bdc = palette[bd];
    int row = (y + BORDER_Y) * FB_W;
    uint32_t* out = fb + row;
    uint8_t* lay = layer + row;
    uint8_t* ci = colorIndex + row;
    for (int i = 0; i < BORDER_X; i++) {
        out[i] = out[FB_W - 1 - i] = bdc;
        lay[i] = lay[FB_W - 1 - i] = LAYER_BACKDROP;
        ci[i] = ci[FB_W - 1 - i] = bd;
    }
    for (int x = 0; x < W; x++) {
        uint8_t c = line[x];
        out[BORDER_X + x] = c ? palette[c] : bdc;
        lay[BORDER_X + x] = c ? src[x] : uint8_t(LAYER_BACKDROP);
        ci[BORDER_X + x] = c ? c : bd;
    }
    auto fillRows = [&](int from, int to) {
        for (int r = from; r < to; r++)
            for (int x = 0; x < FB_W; x++) {
                fb[r * FB_W + x] = bdc;
                layer[r * FB_W + x] = LAYER_BACKDROP;
                colorIndex[r * FB_W + x] = bd;
            }
    };
    if (y == 0) fillRows(0, BORDER_Y);
    if (y == H - 1) fillRows(H + BORDER_Y, FB_H);
}
