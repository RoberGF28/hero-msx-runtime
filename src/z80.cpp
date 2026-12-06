// Z80 CPU core: all documented and the commonly used undocumented opcodes
// (IXH/IXL halves, SLL, DDCB register copies, X/Y flag bits).
#include "z80.h"

enum : uint8_t { FC = 0x01, FN = 0x02, FP = 0x04, FX = 0x08, FH = 0x10, FY = 0x20, FZ = 0x40, FS = 0x80 };

static uint8_t sz[256], szp[256];
static bool tablesReady = false;

static void initTables() {
    for (int v = 0; v < 256; v++) {
        uint8_t f = (v & FS) | (v & (FX | FY)) | (v == 0 ? FZ : 0);
        sz[v] = f;
        int bits = 0;
        for (int b = 0; b < 8; b++) bits += (v >> b) & 1;
        szp[v] = f | ((bits & 1) ? 0 : FP);
    }
    tablesReady = true;
}

#define A s.af.b.h
#define F s.af.b.l

Z80::Z80(Z80Bus& b) : bus(b), idx(0), cyc(0) {
    if (!tablesReady) initTables();
    reset();
}

void Z80::reset() {
    s = Z80State{};
    s.af.w = 0xFFFF;
    s.sp.w = 0xFFFF;
    s.pc.w = 0;
}

void Z80::nmi() {
    s.halted = 0;
    s.iff1 = 0;
    push(s.pc.w);
    s.pc.w = 0x66;
}

uint16_t Z80::memAddr() {
    if (idx == 0) return s.hl.w;
    int8_t d = int8_t(fetch());
    uint16_t a = uint16_t(HLX().w + d);
    s.wz.w = a;
    return a;
}

uint8_t Z80::getR(int r, bool plain) {
    switch (r) {
    case 0: return s.bc.b.h;
    case 1: return s.bc.b.l;
    case 2: return s.de.b.h;
    case 3: return s.de.b.l;
    case 4: return (!plain && idx) ? HLX().b.h : s.hl.b.h;
    case 5: return (!plain && idx) ? HLX().b.l : s.hl.b.l;
    default: return A;
    }
}

void Z80::setR(int r, bool plain, uint8_t v) {
    switch (r) {
    case 0: s.bc.b.h = v; break;
    case 1: s.bc.b.l = v; break;
    case 2: s.de.b.h = v; break;
    case 3: s.de.b.l = v; break;
    case 4: if (!plain && idx) HLX().b.h = v; else s.hl.b.h = v; break;
    case 5: if (!plain && idx) HLX().b.l = v; else s.hl.b.l = v; break;
    default: A = v; break;
    }
}

uint16_t Z80::getRP(int p) {
    switch (p) {
    case 0: return s.bc.w;
    case 1: return s.de.w;
    case 2: return HLX().w;
    default: return s.sp.w;
    }
}

void Z80::setRP(int p, uint16_t v) {
    switch (p) {
    case 0: s.bc.w = v; break;
    case 1: s.de.w = v; break;
    case 2: HLX().w = v; break;
    default: s.sp.w = v; break;
    }
}

bool Z80::cond(int c) {
    switch (c) {
    case 0: return !(F & FZ);
    case 1: return (F & FZ) != 0;
    case 2: return !(F & FC);
    case 3: return (F & FC) != 0;
    case 4: return !(F & FP);
    case 5: return (F & FP) != 0;
    case 6: return !(F & FS);
    default: return (F & FS) != 0;
    }
}

void Z80::alu(int op, uint8_t v) {
    uint8_t a = A;
    unsigned c = F & FC;
    unsigned r;
    switch (op) {
    case 0: c = 0; [[fallthrough]];
    case 1:
        r = a + v + c;
        F = sz[r & 0xFF] | ((r >> 8) & FC) | ((a ^ v ^ r) & FH) | ((((a ^ ~v) & (a ^ r)) & 0x80) >> 5);
        A = uint8_t(r);
        break;
    case 2: c = 0; [[fallthrough]];
    case 3:
        r = a - v - c;
        F = sz[r & 0xFF] | FN | ((r >> 8) & FC) | ((a ^ v ^ r) & FH) | ((((a ^ v) & (a ^ r)) & 0x80) >> 5);
        A = uint8_t(r);
        break;
    case 4: A = a & v; F = szp[A] | FH; break;
    case 5: A = a ^ v; F = szp[A]; break;
    case 6: A = a | v; F = szp[A]; break;
    default:
        r = a - v;
        F = (sz[r & 0xFF] & ~(FX | FY)) | (v & (FX | FY)) | FN | ((r >> 8) & FC) | ((a ^ v ^ r) & FH) |
            ((((a ^ v) & (a ^ r)) & 0x80) >> 5);
        break;
    }
}

uint8_t Z80::inc8(uint8_t v) {
    uint8_t r = v + 1;
    F = (F & FC) | sz[r] | ((v ^ r) & FH) | (r == 0x80 ? FP : 0);
    return r;
}

uint8_t Z80::dec8(uint8_t v) {
    uint8_t r = v - 1;
    F = (F & FC) | FN | sz[r] | ((v ^ r) & FH) | (v == 0x80 ? FP : 0);
    return r;
}

uint8_t Z80::rot(int op, uint8_t v) {
    uint8_t r, c;
    switch (op) {
    case 0: r = (v << 1) | (v >> 7); c = v >> 7; break;
    case 1: r = (v >> 1) | (v << 7); c = v & 1; break;
    case 2: r = (v << 1) | (F & FC); c = v >> 7; break;
    case 3: r = (v >> 1) | ((F & FC) << 7); c = v & 1; break;
    case 4: r = v << 1; c = v >> 7; break;
    case 5: r = (v >> 1) | (v & 0x80); c = v & 1; break;
    case 6: r = (v << 1) | 1; c = v >> 7; break;
    default: r = v >> 1; c = v & 1; break;
    }
    F = szp[r] | c;
    return r;
}

void Z80::add16(Reg16& d, uint16_t v) {
    unsigned r = d.w + v;
    s.wz.w = d.w + 1;
    F = (F & (FS | FZ | FP)) | ((r >> 16) & FC) | (((d.w ^ v ^ r) >> 8) & FH) | ((r >> 8) & (FX | FY));
    d.w = uint16_t(r);
}

void Z80::adc16(uint16_t v) {
    unsigned hl = s.hl.w, r = hl + v + (F & FC);
    s.wz.w = hl + 1;
    F = ((r >> 8) & (FS | FX | FY)) | ((r & 0xFFFF) ? 0 : FZ) | ((r >> 16) & FC) | (((hl ^ v ^ r) >> 8) & FH) |
        ((((hl ^ ~unsigned(v)) & (hl ^ r)) & 0x8000) >> 13);
    s.hl.w = uint16_t(r);
}

void Z80::sbc16(uint16_t v) {
    unsigned hl = s.hl.w, r = hl - v - (F & FC);
    s.wz.w = hl + 1;
    F = FN | ((r >> 8) & (FS | FX | FY)) | ((r & 0xFFFF) ? 0 : FZ) | ((r >> 16) & FC) | (((hl ^ v ^ r) >> 8) & FH) |
        ((((hl ^ v) & (hl ^ r)) & 0x8000) >> 13);
    s.hl.w = uint16_t(r);
}

void Z80::daa() {
    uint8_t a = A, f = F, diff = 0, c = f & FC, h;
    if ((f & FH) || (a & 0x0F) > 9) diff = 0x06;
    if (c || a > 0x99) { diff |= 0x60; c = FC; }
    if (f & FN) { h = ((f & FH) && (a & 0x0F) < 6) ? FH : 0; a -= diff; }
    else        { h = ((a & 0x0F) > 9) ? FH : 0; a += diff; }
    A = a;
    F = szp[a] | c | h | (f & FN);
}

void Z80::interrupt() {
    s.halted = 0;
    s.iff1 = s.iff2 = 0;
    s.r = (s.r & 0x80) | ((s.r + 1) & 0x7F);
    push(s.pc.w);
    if (s.im == 2) {
        s.pc.w = rd16(uint16_t((s.i << 8) | 0xFF));
        cyc = 19;
    } else {
        s.pc.w = 0x38;
        cyc = 13;
    }
    s.wz.w = s.pc.w;
}

int Z80::step() {
    cyc = 0;
    if (s.irqLine && s.iff1 && !s.eiDelay) {
        interrupt();
        return cyc;
    }
    s.eiDelay = 0;
    if (s.halted) {
        s.r = (s.r & 0x80) | ((s.r + 1) & 0x7F);
        return 5;
    }
    idx = 0;
    uint8_t op = fetchOp();
    while (op == 0xDD || op == 0xFD) {
        idx = (op == 0xDD) ? 1 : 2;
        cyc += 4;
        op = fetchOp();
    }
    if (op == 0xCB) execCB();
    else if (op == 0xED) { idx = 0; execED(); }
    else execMain(op);
    return cyc;
}

void Z80::execMain(uint8_t op) {
    int x = op >> 6, y = (op >> 3) & 7, z = op & 7, p = y >> 1, q = y & 1;
    switch (x) {
    case 0:
        switch (z) {
        case 0:
            switch (y) {
            case 0: cyc += 4; break;
            case 1: { uint16_t t = s.af.w; s.af.w = s.af2; s.af2 = t; cyc += 4; break; }
            case 2: {
                int8_t d = int8_t(fetch());
                if (--s.bc.b.h) { s.pc.w += d; s.wz.w = s.pc.w; cyc += 13; } else cyc += 8;
                break;
            }
            case 3: { int8_t d = int8_t(fetch()); s.pc.w += d; s.wz.w = s.pc.w; cyc += 12; break; }
            default: {
                int8_t d = int8_t(fetch());
                if (cond(y - 4)) { s.pc.w += d; s.wz.w = s.pc.w; cyc += 12; } else cyc += 7;
                break;
            }
            }
            break;
        case 1:
            if (!q) { setRP(p, fetch16()); cyc += 10; }
            else { add16(HLX(), getRP(p)); cyc += 11; }
            break;
        case 2:
            if (!q) {
                switch (p) {
                case 0: wr(s.bc.w, A); s.wz.w = ((s.bc.w + 1) & 0xFF) | (A << 8); cyc += 7; break;
                case 1: wr(s.de.w, A); s.wz.w = ((s.de.w + 1) & 0xFF) | (A << 8); cyc += 7; break;
                case 2: { uint16_t a = fetch16(); wr16(a, HLX().w); s.wz.w = a + 1; cyc += 16; break; }
                default: { uint16_t a = fetch16(); wr(a, A); s.wz.w = ((a + 1) & 0xFF) | (A << 8); cyc += 13; break; }
                }
            } else {
                switch (p) {
                case 0: A = rd(s.bc.w); s.wz.w = s.bc.w + 1; cyc += 7; break;
                case 1: A = rd(s.de.w); s.wz.w = s.de.w + 1; cyc += 7; break;
                case 2: { uint16_t a = fetch16(); HLX().w = rd16(a); s.wz.w = a + 1; cyc += 16; break; }
                default: { uint16_t a = fetch16(); A = rd(a); s.wz.w = a + 1; cyc += 13; break; }
                }
            }
            break;
        case 3:
            setRP(p, uint16_t(getRP(p) + (q ? -1 : 1)));
            cyc += 6;
            break;
        case 4:
            if (y == 6) { uint16_t a = memAddr(); wr(a, inc8(rd(a))); cyc += idx ? 19 : 11; }
            else { setR(y, false, inc8(getR(y, false))); cyc += 4; }
            break;
        case 5:
            if (y == 6) { uint16_t a = memAddr(); wr(a, dec8(rd(a))); cyc += idx ? 19 : 11; }
            else { setR(y, false, dec8(getR(y, false))); cyc += 4; }
            break;
        case 6:
            if (y == 6) { uint16_t a = memAddr(); wr(a, fetch()); cyc += idx ? 15 : 10; }
            else { setR(y, false, fetch()); cyc += 7; }
            break;
        default:
            switch (y) {
            case 0: A = (A << 1) | (A >> 7); F = (F & (FS | FZ | FP)) | (A & (FX | FY | FC)); break;
            case 1: F = (F & (FS | FZ | FP)) | (A & FC); A = (A >> 1) | (A << 7); F |= A & (FX | FY); break;
            case 2: { uint8_t c = A >> 7; A = (A << 1) | (F & FC); F = (F & (FS | FZ | FP)) | c | (A & (FX | FY)); break; }
            case 3: { uint8_t c = A & 1; A = (A >> 1) | ((F & FC) << 7); F = (F & (FS | FZ | FP)) | c | (A & (FX | FY)); break; }
            case 4: daa(); break;
            case 5: A = ~A; F = (F & (FS | FZ | FP | FC)) | FH | FN | (A & (FX | FY)); break;
            case 6: F = (F & (FS | FZ | FP)) | FC | (A & (FX | FY)); break;
            default: F = ((F & (FS | FZ | FP)) | ((F & FC) ? FH : FC) | (A & (FX | FY))); break;
            }
            cyc += 4;
            break;
        }
        break;

    case 1:
        if (y == 6 && z == 6) { s.halted = 1; cyc += 4; }
        else if (y == 6) { uint16_t a = memAddr(); wr(a, getR(z, true)); cyc += idx ? 15 : 7; }
        else if (z == 6) { uint16_t a = memAddr(); setR(y, true, rd(a)); cyc += idx ? 15 : 7; }
        else { setR(y, false, getR(z, false)); cyc += 4; }
        break;

    case 2:
        if (z == 6) { uint16_t a = memAddr(); alu(y, rd(a)); cyc += idx ? 15 : 7; }
        else { alu(y, getR(z, false)); cyc += 4; }
        break;

    default:
        switch (z) {
        case 0:
            if (cond(y)) { s.pc.w = pop(); s.wz.w = s.pc.w; cyc += 11; } else cyc += 5;
            break;
        case 1:
            if (!q) {
                uint16_t v = pop();
                if (p == 3) s.af.w = v; else setRP(p, v);
                cyc += 10;
            } else {
                switch (p) {
                case 0: s.pc.w = pop(); s.wz.w = s.pc.w; cyc += 10; break;
                case 1: {
                    uint16_t t;
                    t = s.bc.w; s.bc.w = s.bc2; s.bc2 = t;
                    t = s.de.w; s.de.w = s.de2; s.de2 = t;
                    t = s.hl.w; s.hl.w = s.hl2; s.hl2 = t;
                    cyc += 4;
                    break;
                }
                case 2: s.pc.w = HLX().w; cyc += 4; break;
                default: s.sp.w = HLX().w; cyc += 6; break;
                }
            }
            break;
        case 2: {
            uint16_t a = fetch16();
            s.wz.w = a;
            if (cond(y)) s.pc.w = a;
            cyc += 10;
            break;
        }
        case 3:
            switch (y) {
            case 0: s.pc.w = fetch16(); s.wz.w = s.pc.w; cyc += 10; break;
            case 1: break; // CB prefix handled in step()
            case 2: {
                uint8_t n = fetch();
                bus.out(uint16_t((A << 8) | n), A);
                s.wz.w = ((n + 1) & 0xFF) | (A << 8);
                cyc += 11;
                break;
            }
            case 3: {
                uint8_t n = fetch();
                uint16_t port = uint16_t((A << 8) | n);
                s.wz.w = port + 1;
                A = bus.in(port);
                cyc += 11;
                break;
            }
            case 4: {
                uint16_t t = rd16(s.sp.w);
                wr16(s.sp.w, HLX().w);
                HLX().w = t;
                s.wz.w = t;
                cyc += 19;
                break;
            }
            case 5: { uint16_t t = s.de.w; s.de.w = s.hl.w; s.hl.w = t; cyc += 4; break; }
            case 6: s.iff1 = s.iff2 = 0; cyc += 4; break;
            default: s.iff1 = s.iff2 = 1; s.eiDelay = 1; cyc += 4; break;
            }
            break;
        case 4: {
            uint16_t a = fetch16();
            s.wz.w = a;
            if (cond(y)) { push(s.pc.w); s.pc.w = a; cyc += 17; } else cyc += 10;
            break;
        }
        case 5:
            if (!q) {
                push(p == 3 ? s.af.w : getRP(p));
                cyc += 11;
            } else if (p == 0) {
                uint16_t a = fetch16();
                push(s.pc.w);
                s.pc.w = a;
                s.wz.w = a;
                cyc += 17;
            }
            break; // DD/ED/FD prefixes handled in step()
        case 6:
            alu(y, fetch());
            cyc += 7;
            break;
        default:
            push(s.pc.w);
            s.pc.w = uint16_t(y * 8);
            s.wz.w = s.pc.w;
            cyc += 11;
            break;
        }
        break;
    }
}

void Z80::execCB() {
    uint16_t a = 0;
    uint8_t op, v;
    if (idx) {
        int8_t d = int8_t(fetch());
        a = uint16_t(HLX().w + d);
        s.wz.w = a;
        op = fetch();
    } else {
        op = fetchOp();
    }
    int x = op >> 6, y = (op >> 3) & 7, z = op & 7;
    bool mem = idx || z == 6;
    if (mem) { if (!idx) a = s.hl.w; v = rd(a); }
    else v = getR(z, true);

    if (x == 1) {
        F = (F & FC) | FH | ((v & (1 << y)) ? 0 : (FZ | FP)) | ((y == 7 && (v & 0x80)) ? FS : 0);
        F |= mem ? (s.wz.b.h & (FX | FY)) : (v & (FX | FY));
        cyc += idx ? 16 : (mem ? 12 : 8);
        return;
    }
    uint8_t r;
    if (x == 0) r = rot(y, v);
    else if (x == 2) r = v & ~(1 << y);
    else r = v | (1 << y);

    if (mem) {
        wr(a, r);
        if (idx && z != 6) setR(z, true, r);   // undocumented copy into register
        cyc += idx ? 19 : 15;
    } else {
        setR(z, true, r);
        cyc += 8;
    }
}

void Z80::execED() {
    uint8_t op = fetchOp();
    int x = op >> 6, y = (op >> 3) & 7, z = op & 7, p = y >> 1, q = y & 1;
    if (x == 1) {
        switch (z) {
        case 0: {
            uint8_t v = bus.in(s.bc.w);
            if (y != 6) setR(y, true, v);
            F = (F & FC) | szp[v];
            s.wz.w = s.bc.w + 1;
            cyc += 12;
            break;
        }
        case 1:
            bus.out(s.bc.w, y == 6 ? 0 : getR(y, true));
            s.wz.w = s.bc.w + 1;
            cyc += 12;
            break;
        case 2:
            if (q) adc16(getRP(p)); else sbc16(getRP(p));
            cyc += 15;
            break;
        case 3: {
            uint16_t a = fetch16();
            if (!q) wr16(a, getRP(p)); else setRP(p, rd16(a));
            s.wz.w = a + 1;
            cyc += 20;
            break;
        }
        case 4: { uint8_t t = A; A = 0; alu(2, t); cyc += 8; break; }
        case 5: s.pc.w = pop(); s.wz.w = s.pc.w; s.iff1 = s.iff2; cyc += 14; break;
        case 6: { static const uint8_t m[8] = {0, 0, 1, 2, 0, 0, 1, 2}; s.im = m[y]; cyc += 8; break; }
        default:
            switch (y) {
            case 0: s.i = A; cyc += 9; break;
            case 1: s.r = A; cyc += 9; break;
            case 2: A = s.i; F = (F & FC) | sz[A] | (s.iff2 ? FP : 0); cyc += 9; break;
            case 3: A = s.r; F = (F & FC) | sz[A] | (s.iff2 ? FP : 0); cyc += 9; break;
            case 4: {
                uint8_t v = rd(s.hl.w);
                wr(s.hl.w, uint8_t((A << 4) | (v >> 4)));
                A = (A & 0xF0) | (v & 0x0F);
                F = (F & FC) | szp[A];
                s.wz.w = s.hl.w + 1;
                cyc += 18;
                break;
            }
            case 5: {
                uint8_t v = rd(s.hl.w);
                wr(s.hl.w, uint8_t((v << 4) | (A & 0x0F)));
                A = (A & 0xF0) | (v >> 4);
                F = (F & FC) | szp[A];
                s.wz.w = s.hl.w + 1;
                cyc += 18;
                break;
            }
            default: cyc += 8; break;
            }
            break;
        }
        return;
    }
    if (x == 2 && z <= 3 && y >= 4) {
        int dir = (y & 1) ? -1 : 1;
        bool rep = y >= 6;
        switch (z) {
        case 0: {
            uint8_t v = rd(s.hl.w);
            wr(s.de.w, v);
            s.hl.w += dir; s.de.w += dir; s.bc.w--;
            uint8_t n = v + A;
            F = (F & (FS | FZ | FC)) | (s.bc.w ? FP : 0) | (n & FX) | ((n & 2) ? FY : 0);
            if (rep && s.bc.w) { s.pc.w -= 2; s.wz.w = s.pc.w + 1; cyc += 21; } else cyc += 16;
            break;
        }
        case 1: {
            uint8_t v = rd(s.hl.w);
            uint8_t r = A - v;
            s.hl.w += dir; s.bc.w--;
            s.wz.w += dir;
            F = (F & FC) | FN | (sz[r] & (FS | FZ)) | ((A ^ v ^ r) & FH) | (s.bc.w ? FP : 0);
            uint8_t n = r - ((F & FH) ? 1 : 0);
            F |= (n & FX) | ((n & 2) ? FY : 0);
            if (rep && s.bc.w && r != 0) { s.pc.w -= 2; s.wz.w = s.pc.w + 1; cyc += 21; } else cyc += 16;
            break;
        }
        case 2: {
            uint8_t v = bus.in(s.bc.w);
            wr(s.hl.w, v);
            s.hl.w += dir;
            s.bc.b.h--;
            F = sz[s.bc.b.h] | ((v & 0x80) ? FN : 0);
            if (rep && s.bc.b.h) { s.pc.w -= 2; cyc += 21; } else cyc += 16;
            break;
        }
        default: {
            uint8_t v = rd(s.hl.w);
            s.bc.b.h--;
            bus.out(s.bc.w, v);
            s.hl.w += dir;
            F = sz[s.bc.b.h] | ((v & 0x80) ? FN : 0);
            if (rep && s.bc.b.h) { s.pc.w -= 2; cyc += 21; } else cyc += 16;
            break;
        }
        }
        return;
    }
    cyc += 8; // undefined ED opcodes act as NOP
}
