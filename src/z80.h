// Z80 CPU core
#pragma once
#include <cstdint>

class Z80Bus {
public:
    virtual ~Z80Bus() {}
    virtual uint8_t read(uint16_t addr) = 0;
    virtual void write(uint16_t addr, uint8_t v) = 0;
    virtual uint8_t in(uint16_t port) = 0;
    virtual void out(uint16_t port, uint8_t v) = 0;
};

union Reg16 {
    uint16_t w;
    struct { uint8_t l, h; } b;   // little-endian host assumed (x86/ARM)
};

// Plain-old-data CPU state (copied wholesale for save states)
struct Z80State {
    Reg16 af, bc, de, hl, ix, iy, sp, pc, wz;
    uint16_t af2, bc2, de2, hl2;
    uint8_t i, r;
    uint8_t iff1, iff2, im, halted;
    uint8_t irqLine, eiDelay;
};

class Z80 {
public:
    explicit Z80(Z80Bus& bus);
    void reset();
    int step();                       // execute one instruction (or interrupt), return T-states
    void setIRQ(bool level) { s.irqLine = level; }
    void nmi();

    Z80State s;

private:
    Z80Bus& bus;
    int idx;        // 0 = HL, 1 = IX, 2 = IY (current prefix)
    int cyc;

    uint8_t rd(uint16_t a) { return bus.read(a); }
    void wr(uint16_t a, uint8_t v) { bus.write(a, v); }
    uint16_t rd16(uint16_t a) { return rd(a) | (rd(uint16_t(a + 1)) << 8); }
    void wr16(uint16_t a, uint16_t v) { wr(a, v & 0xFF); wr(uint16_t(a + 1), v >> 8); }
    uint8_t fetch() { return rd(s.pc.w++); }
    uint16_t fetch16() { uint16_t v = rd16(s.pc.w); s.pc.w += 2; return v; }
    uint8_t fetchOp() { s.r = (s.r & 0x80) | ((s.r + 1) & 0x7F); cyc += 1; /* MSX M1 wait */ return rd(s.pc.w++); }
    void push(uint16_t v) { s.sp.w -= 2; wr16(s.sp.w, v); }
    uint16_t pop() { uint16_t v = rd16(s.sp.w); s.sp.w += 2; return v; }

    Reg16& HLX() { return idx == 0 ? s.hl : (idx == 1 ? s.ix : s.iy); }
    uint16_t memAddr();               // (HL) or (IX+d)/(IY+d)
    uint8_t getR(int r, bool plain);  // r 0..7 except 6
    void setR(int r, bool plain, uint8_t v);
    uint16_t getRP(int p);
    void setRP(int p, uint16_t v);
    bool cond(int c);

    void alu(int op, uint8_t v);
    uint8_t inc8(uint8_t v);
    uint8_t dec8(uint8_t v);
    uint8_t rot(int op, uint8_t v);
    void add16(Reg16& d, uint16_t v);
    void adc16(uint16_t v);
    void sbc16(uint16_t v);
    void daa();

    void execMain(uint8_t op);
    void execCB();
    void execED();
    void interrupt();
};
