#include "msx.h"
#include <cstdio>
#include <cstring>
#include <fstream>

// Slot layout: 0 = built-in BIOS replacement, 1 = cartridge, 2 = empty, 3 = 64KB RAM
enum { SLOT_BIOS = 0, SLOT_CART = 1, SLOT_RAM = 3 };

// System RAM variables used by the BIOS replacement
enum : uint16_t {
    RG0SAV = 0xF3DF, STATFL = 0xF3E7, FORCLR = 0xF3E9, BAKCLR = 0xF3EA, BDRCLR = 0xF3EB,
    JIFFY = 0xFC9E, EXPTBL = 0xFCC1, SCRMOD = 0xFCAF, NEWKEY = 0xFBE5, OLDKEY = 0xFBDA,
    H_KEYI = 0xFD9A, H_TIMI = 0xFD9F,
};

static const uint16_t INT_HANDLER = 0x0300;
static const uint16_t BOOT_IDLE = 0x0380;
static const uint16_t HLE_KEYSCAN = 0x01F0;

MSX::MSX() : cpu(*this) {
    buildBios();
    std::memset(keyMatrix, 0xFF, sizeof(keyMatrix));
    psg.readPortA = [this](uint8_t r15) -> uint8_t {
        int port = (r15 & 0x40) ? 1 : 0;
        uint8_t j = joy[port];
        // Active-low joystick lines, bit 6 = JIS keyboard layout, bit 7 = cassette input
        return uint8_t(0x40 | (~j & 0x3F) | 0x80);
    };
    reset();
}

void MSX::buildBios() {
    std::memset(bios, 0xFF, sizeof(bios));
    std::memset(trap, 0, sizeof(trap));
    // Every BIOS jump-table entry is a trap handled in C++ (falls back to RET).
    for (int a = 0x0000; a < 0x0160; a++) bios[a] = 0xC9;
    static const uint16_t entries[] = {
        0x000C, 0x0014, 0x001C, 0x0024, 0x003E, 0x0041, 0x0044, 0x0047, 0x004A, 0x004D, 0x0050, 0x0053,
        0x0056, 0x0059, 0x005C, 0x005F, 0x0062, 0x0069, 0x006C, 0x006F, 0x0072, 0x0075, 0x0090, 0x0093,
        0x0096, 0x009C, 0x009F, 0x00C0, 0x00C3, 0x00D5, 0x00D8, 0x0138, 0x013B, 0x013E, 0x0141, 0x0156,
        0x0008, 0x0010, 0x0018, 0x0020, 0x0028, 0x0030, 0x0003, 0x00A2, 0x00A5, 0x00A8, 0x00AB, 0x00AE,
        0x00B1, 0x00B4, 0x00B7, 0x00BA, 0x00BD, 0x00C6, 0x00C9, 0x00CC, 0x00CF, 0x00D2, 0x00DB, 0x00DE,
        0x00E1, 0x00E4, 0x0084, 0x0087, 0x008A, 0x008D, 0x007B, 0x007E, 0x0081, 0x0066, 0x0144, 0x0147,
        0x014A, 0x014D, 0x0150, 0x0153, 0x0135, 0x0132, 0x012D, 0x0159, 0x015C,
    };
    for (uint16_t e : entries) trap[e] = true;
    trap[HLE_KEYSCAN] = true;
    bios[HLE_KEYSCAN] = 0xC9;

    // Machine identification bytes
    bios[0x0004] = 0x00; bios[0x0005] = 0x00;  // CGTABL (no font in ROM)
    bios[0x0006] = 0x98; bios[0x0007] = 0x98;  // VDP read/write ports
    bios[0x002B] = 0x00;                       // Japanese charset, 60 Hz
    bios[0x002C] = 0x00;
    bios[0x002D] = 0x00;                       // MSX1

    // RST 38h -> interrupt handler
    bios[0x0038] = 0xC3; bios[0x0039] = INT_HANDLER & 0xFF; bios[0x003A] = INT_HANDLER >> 8;
    trap[0x0038] = false;

    static const uint8_t handler[] = {
        0xE5, 0xD5, 0xC5, 0xF5,             // push hl,de,bc,af
        0xD9, 0x08,                         // exx ; ex af,af'
        0xE5, 0xD5, 0xC5, 0xF5,             // push hl,de,bc,af
        0xFD, 0xE5, 0xDD, 0xE5,             // push iy ; push ix
        0xCD, H_KEYI & 0xFF, H_KEYI >> 8,   // call H.KEYI
        0xDB, 0x99,                         // in a,(99h)
        0xA7,                               // and a
        0xF2, 0x00, 0x00,                   // jp p,skip (patched below)
        0x32, STATFL & 0xFF, STATFL >> 8,   // ld (STATFL),a
        0xCD, H_TIMI & 0xFF, H_TIMI >> 8,   // call H.TIMI
        0x2A, JIFFY & 0xFF, JIFFY >> 8,     // ld hl,(JIFFY)
        0x23,                               // inc hl
        0x22, JIFFY & 0xFF, JIFFY >> 8,     // ld (JIFFY),hl
        0xCD, HLE_KEYSCAN & 0xFF, HLE_KEYSCAN >> 8, // call keyscan (HLE)
        // skip:
        0xDD, 0xE1, 0xFD, 0xE1,             // pop ix ; pop iy
        0xF1, 0xC1, 0xD1, 0xE1,             // pop af,bc,de,hl
        0x08, 0xD9,                         // ex af,af' ; exx
        0xF1, 0xC1, 0xD1, 0xE1,             // pop af,bc,de,hl
        0xFB, 0xC9,                         // ei ; ret
    };
    std::memcpy(bios + INT_HANDLER, handler, sizeof(handler));
    uint16_t skip = INT_HANDLER + 39;
    bios[INT_HANDLER + 21] = skip & 0xFF;
    bios[INT_HANDLER + 22] = skip >> 8;

    // Where INIT returns to if the cartridge ever gives control back: ei / halt / jr $-2
    bios[BOOT_IDLE] = 0xFB; bios[BOOT_IDLE + 1] = 0x76; bios[BOOT_IDLE + 2] = 0x18; bios[BOOT_IDLE + 3] = 0xFC;
}

bool MSX::loadROM(const std::string& path, std::string& err) {
    std::ifstream f(path, std::ios::binary);
    if (!f) { err = "cannot open " + path; return false; }
    std::vector<uint8_t> data((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    if (data.size() < 16 || data.size() > 0x8000) {
        err = "unsupported ROM size (expected a plain 8/16/32 KB cartridge)";
        return false;
    }
    if (data[0] != 'A' || data[1] != 'B') { err = "not an MSX cartridge (missing AB header)"; return false; }
    // Pad / mirror to 32 KB so pages 1 and 2 are always backed.
    rom.assign(0x8000, 0xFF);
    for (size_t i = 0; i < 0x8000; i++) rom[i] = data[i % data.size()];
    initAddr = uint16_t(data[2] | (data[3] << 8));
    reset();
    return true;
}

void MSX::reset() {
    std::memset(ram, 0, sizeof(ram));
    vdp.reset();
    psg.reset();
    cpu.reset();
    std::memset(keyMatrix, 0xFF, sizeof(keyMatrix));
    ppiC = 0;
    cycleDebt = 0;

    // State the real BIOS leaves behind before calling a cartridge's INIT routine.
    for (uint16_t a = 0xFD9A; a < 0xFFCA; a += 5) ram[a] = 0xC9;   // all hooks = RET
    ram[EXPTBL] = ram[EXPTBL + 1] = ram[EXPTBL + 2] = ram[EXPTBL + 3] = 0;
    ram[FORCLR] = 15; ram[BAKCLR] = 4; ram[BDRCLR] = 4;
    setScreenMode(1);

    primarySlot = (SLOT_RAM << 6) | (SLOT_RAM << 4) | (SLOT_CART << 2) | SLOT_BIOS;
    // The BIOS calls INIT through an inter-slot call, which switches the page that
    // holds the INIT address to the cartridge slot. Some cartridges (this one included)
    // point INIT into page 0 and take over the whole machine from there.
    if (initAddr && initAddr < 0x4000) primarySlot = (primarySlot & ~3) | SLOT_CART;
    cpu.s.sp.w = 0xF380;
    cpu.s.sp.w -= 2;
    ram[cpu.s.sp.w] = BOOT_IDLE & 0xFF;
    ram[cpu.s.sp.w + 1] = BOOT_IDLE >> 8;
    cpu.s.pc.w = initAddr ? initAddr : BOOT_IDLE;
    cpu.s.im = 1;
    cpu.s.iff1 = cpu.s.iff2 = 0;
}

void MSX::setKey(int row, int bit, bool down) {
    if (row < 0 || row > 10) return;
    if (down) keyMatrix[row] &= ~(1 << bit);
    else keyMatrix[row] |= (1 << bit);
}

// ---------------------------------------------------------------- memory

bool MSX::slotRead(int slot, uint16_t a, uint8_t& v) {
    switch (slot) {
    case SLOT_BIOS: v = a < 0x8000 ? bios[a] : 0xFF; return true;
    case SLOT_CART:
        // Cartridge ROM is incompletely decoded, so it mirrors through all four pages.
        v = rom.empty() ? 0xFF : rom[uint16_t(a - 0x4000) & 0x7FFF];
        return true;
    case SLOT_RAM: v = ram[a]; return true;
    default: v = 0xFF; return true;
    }
}

void MSX::slotWrite(int slot, uint16_t a, uint8_t v) {
    if (slot == SLOT_RAM) ram[a] = v;
}

uint8_t MSX::read(uint16_t a) {
    if (a == 0xFFFF) return 0xFF;   // no expanded slots
    uint8_t v;
    slotRead((primarySlot >> ((a >> 14) * 2)) & 3, a, v);
    return v;
}

void MSX::write(uint16_t a, uint8_t v) {
    if (a == 0xFFFF) return;
    slotWrite((primarySlot >> ((a >> 14) * 2)) & 3, a, v);
}

// ---------------------------------------------------------------- I/O

uint8_t MSX::in(uint16_t port) {
    switch (port & 0xFF) {
    case 0x98: return vdp.readData();
    case 0x99: { uint8_t v = vdp.readStatus(); cpu.setIRQ(vdp.irq()); return v; }
    case 0xA2: return psg.readData();
    case 0xA8: return primarySlot;
    case 0xA9: return (ppiC & 0x0F) <= 10 ? keyMatrix[ppiC & 0x0F] : 0xFF;
    case 0xAA: return ppiC;
    default: return 0xFF;
    }
}

void MSX::out(uint16_t port, uint8_t v) {
    switch (port & 0xFF) {
    case 0x98: vdp.writeData(v); break;
    case 0x99: vdp.writeCtrl(v); cpu.setIRQ(vdp.irq()); break;
    case 0xA0: psg.writeAddr(v); break;
    case 0xA1: psg.writeData(v); break;
    case 0xA8: primarySlot = v; break;
    case 0xAA: ppiC = v; break;
    case 0xAB:
        if (!(v & 0x80)) {   // bit set/reset of port C
            int bit = (v >> 1) & 7;
            if (v & 1) ppiC |= (1 << bit); else ppiC &= ~(1 << bit);
        }
        break;
    default: break;
    }
}

// ---------------------------------------------------------------- BIOS HLE

void MSX::hleRet() { cpu.s.pc.w = uint16_t(read(cpu.s.sp.w) | (read(cpu.s.sp.w + 1) << 8)); cpu.s.sp.w += 2; }

void MSX::setScreenMode(int mode) {
    static const uint8_t regs[4][8] = {
        {0x00, 0xF0, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00},  // SCREEN 0 text
        {0x00, 0xE0, 0x06, 0x80, 0x00, 0x36, 0x07, 0x00},  // SCREEN 1 graphics I
        {0x02, 0xE0, 0x06, 0xFF, 0x03, 0x36, 0x07, 0x00},  // SCREEN 2 graphics II
        {0x00, 0xE8, 0x02, 0x00, 0x00, 0x36, 0x07, 0x00},  // SCREEN 3 multicolor
    };
    mode &= 3;
    for (int r = 0; r < 8; r++) {
        uint8_t v = regs[mode][r];
        if (r == 7) v = uint8_t(mode == 0 ? (ram[FORCLR] << 4) | ram[BAKCLR] : ram[BDRCLR]);
        vdp.writeReg(r, v);
        ram[RG0SAV + r] = v;
    }
    ram[SCRMOD] = uint8_t(mode);
    if (mode == 2) {
        for (int i = 0; i < 768; i++) vdp.pokeVram(uint16_t(0x1800 + i), uint8_t(i & 0xFF));
        for (int i = 0; i < 0x1800; i++) vdp.pokeVram(uint16_t(i), 0);
        for (int i = 0; i < 0x1800; i++) vdp.pokeVram(uint16_t(0x2000 + i), uint8_t((ram[FORCLR] << 4) | ram[BAKCLR]));
    } else if (mode == 1) {
        for (int i = 0; i < 768; i++) vdp.pokeVram(uint16_t(0x1800 + i), 0x20);
    }
    for (int i = 0; i < 32; i++) vdp.pokeVram(uint16_t(0x1B00 + i * 4), 0xD1);
}

uint8_t MSX::stick(int n) {
    bool u, d, l, r;
    if (n == 0) {
        uint8_t row = keyMatrix[8];
        l = !(row & 0x10); u = !(row & 0x20); d = !(row & 0x40); r = !(row & 0x80);
    } else {
        uint8_t j = joy[(n - 1) & 1];
        u = j & 1; d = j & 2; l = j & 4; r = j & 8;
    }
    if (u && r) return 2;
    if (d && r) return 4;
    if (d && l) return 6;
    if (u && l) return 8;
    if (u) return 1;
    if (r) return 3;
    if (d) return 5;
    if (l) return 7;
    return 0;
}

void MSX::hle(uint16_t pc) {
    Z80State& s = cpu.s;
    uint8_t& A = s.af.b.h;
    switch (pc) {
    case 0x000C: {  // RDSLT
        uint8_t v; slotRead(A & 3, s.hl.w, v); A = v; break;
    }
    case 0x0014: slotWrite(A & 3, s.hl.w, s.de.b.l); break;            // WRSLT
    case 0x0024: {  // ENASLT
        int page = s.hl.b.h >> 6;
        primarySlot = uint8_t((primarySlot & ~(3 << (page * 2))) | ((A & 3) << (page * 2)));
        break;
    }
    case 0x0041: { uint8_t v = ram[RG0SAV + 1] & ~0x40; ram[RG0SAV + 1] = v; vdp.writeReg(1, v); break; } // DISSCR
    case 0x0044: { uint8_t v = ram[RG0SAV + 1] | 0x40; ram[RG0SAV + 1] = v; vdp.writeReg(1, v); break; }  // ENASCR
    case 0x0047:   // WRTVDP
        vdp.writeReg(s.bc.b.l & 7, s.bc.b.h);
        ram[RG0SAV + (s.bc.b.l & 7)] = s.bc.b.h;
        cpu.setIRQ(vdp.irq());
        break;
    case 0x004A: A = vdp.peekVram(s.hl.w); break;                   // RDVRM
    case 0x004D: vdp.pokeVram(s.hl.w, A); break;                    // WRTVRM
    case 0x0050: vdp.setAddr(s.hl.w, false); break;                 // SETRD
    case 0x0053: vdp.setAddr(s.hl.w, true); break;                  // SETWRT
    case 0x0056:                                                     // FILVRM
        for (uint16_t i = 0; i < s.bc.w; i++) vdp.pokeVram(uint16_t(s.hl.w + i), A);
        break;
    case 0x0059:                                                     // LDIRMV
        for (uint16_t i = 0; i < s.bc.w; i++) write(uint16_t(s.de.w + i), vdp.peekVram(uint16_t(s.hl.w + i)));
        break;
    case 0x005C:                                                     // LDIRVM
        for (uint16_t i = 0; i < s.bc.w; i++) vdp.pokeVram(uint16_t(s.de.w + i), read(uint16_t(s.hl.w + i)));
        break;
    case 0x005F: setScreenMode(A); break;                            // CHGMOD
    case 0x0062: {                                                   // CHGCLR
        uint8_t v = ram[SCRMOD] == 0 ? uint8_t((ram[FORCLR] << 4) | ram[BAKCLR]) : ram[BDRCLR];
        vdp.writeReg(7, v); ram[RG0SAV + 7] = v;
        break;
    }
    case 0x0069:                                                     // CLRSPR
        for (int i = 0; i < 0x800; i++) vdp.pokeVram(uint16_t(0x3800 + i), 0);
        for (int i = 0; i < 32; i++) {
            vdp.pokeVram(uint16_t(0x1B00 + i * 4), 0xD1);
            vdp.pokeVram(uint16_t(0x1B00 + i * 4 + 1), 0);
            vdp.pokeVram(uint16_t(0x1B00 + i * 4 + 2), uint8_t(i));
            vdp.pokeVram(uint16_t(0x1B00 + i * 4 + 3), ram[FORCLR]);
        }
        break;
    case 0x006C: setScreenMode(0); break;                            // INITXT
    case 0x006F: setScreenMode(1); break;                            // INIT32
    case 0x0072: setScreenMode(2); break;                            // INIGRP
    case 0x0075: setScreenMode(3); break;                            // INIMLT
    case 0x0090:                                                     // GICINI
        for (int r = 0; r < 14; r++) { psg.writeAddr(uint8_t(r)); psg.writeData(r == 7 ? 0xB8 : 0); }
        break;
    case 0x0093: psg.writeAddr(A); psg.writeData(s.de.b.l); break;   // WRTPSG
    case 0x0096: psg.writeAddr(A); A = psg.readData(); break;        // RDPSG
    case 0x009C: s.af.b.l |= 0x40; break;                            // CHSNS: no key in buffer (Z set)
    case 0x009F: A = 0x0D; break;                                    // CHGET
    case 0x00D5: A = stick(A); break;                                // GTSTCK
    case 0x00D8: {                                                   // GTTRIG
        bool t = false;
        switch (A) {
        case 0: t = !(keyMatrix[8] & 1); break;
        case 1: t = joy[0] & 0x10; break;
        case 2: t = joy[1] & 0x10; break;
        case 3: t = joy[0] & 0x20; break;
        case 4: t = joy[1] & 0x20; break;
        }
        A = t ? 0xFF : 0x00;
        break;
    }
    case 0x0138: A = primarySlot; break;                             // RSLREG
    case 0x013B: primarySlot = A; break;                             // WSLREG
    case 0x013E: A = vdp.readStatus(); cpu.setIRQ(vdp.irq()); break; // RDVDP
    case 0x0141: A = A <= 10 ? keyMatrix[A] : 0xFF; break;           // SNSMAT
    case HLE_KEYSCAN:
        for (int r = 0; r < 11; r++) { ram[OLDKEY + r] = ram[NEWKEY + r]; ram[NEWKEY + r] = keyMatrix[r]; }
        break;
    case 0x003E: case 0x00C0: case 0x00C3: case 0x0156: break;       // INIFNK, BEEP, CLS, KILBUF
    default:
        if (!unknownBiosCalls.count(pc)) {
            unknownBiosCalls.insert(pc);
            std::fprintf(stderr, "[bios] unimplemented BIOS call %04X (from %04X)\n", pc,
                         unsigned(read(s.sp.w) | (read(s.sp.w + 1) << 8)));
        }
        break;
    }
    if (traceBios) std::fprintf(stderr, "[bios] %04X\n", pc);
    hleRet();
}

// ---------------------------------------------------------------- main loop

void MSX::runFrame() {
    for (int line = 0; line < VDP::LINES; line++) {
        cycleDebt += CYCLES_PER_LINE;
        int ran = 0;
        while (cycleDebt > 0) {
            uint16_t pc = cpu.s.pc.w;
            if (pc < 0x200 && trap[pc] && (primarySlot & 3) == SLOT_BIOS && !cpu.s.halted) {
                hle(pc);
                cycleDebt -= 20; ran += 20;
                continue;
            }
            if (traceCount > 0) {
                traceCount--;
                std::fprintf(stderr, "%04X %02X %02X %02X %02X  AF=%04X BC=%04X DE=%04X HL=%04X SP=%04X PS=%02X\n", pc, read(pc), read(pc + 1), read(pc + 2), read(pc + 3),
                             cpu.s.af.w, cpu.s.bc.w, cpu.s.de.w, cpu.s.hl.w, cpu.s.sp.w, primarySlot);
            }
            int c = cpu.step();
            cycleDebt -= c;
            ran += c;
        }
        vdp.scanline(line);
        cpu.setIRQ(vdp.irq());
        psg.run(ran);
    }
}

// ---------------------------------------------------------------- save states

static const char STATE_MAGIC[8] = {'H', 'E', 'R', 'O', 'S', 'T', '0', '1'};

// Layout: magic, CPU, VDP, PSG, 64 KB RAM, primary slot register, PPI port C.
size_t MSX::stateSize() const {
    return 8 + sizeof(cpu.s) + sizeof(vdp.s) + sizeof(psg.s) + sizeof(ram) + 2;
}

void MSX::saveState(std::vector<uint8_t>& out) const {
    out.resize(stateSize());
    uint8_t* p = out.data();
    auto put = [&](const void* src, size_t n) { std::memcpy(p, src, n); p += n; };
    put(STATE_MAGIC, 8);
    put(&cpu.s, sizeof(cpu.s));
    put(&vdp.s, sizeof(vdp.s));
    put(&psg.s, sizeof(psg.s));
    put(ram, sizeof(ram));
    put(&primarySlot, 1);
    put(&ppiC, 1);
}

bool MSX::loadState(const uint8_t* data, size_t size) {
    if (size < stateSize() || std::memcmp(data, STATE_MAGIC, 8) != 0) return false;
    const uint8_t* p = data + 8;
    auto get = [&](void* dst, size_t n) { std::memcpy(dst, p, n); p += n; };
    get(&cpu.s, sizeof(cpu.s));
    get(&vdp.s, sizeof(vdp.s));
    get(&psg.s, sizeof(psg.s));
    get(ram, sizeof(ram));
    get(&primarySlot, 1);
    get(&ppiC, 1);
    psg.samples.clear();
    return true;
}

bool MSX::saveState(const std::string& path) {
    std::vector<uint8_t> buf;
    saveState(buf);
    std::ofstream f(path, std::ios::binary);
    if (!f) return false;
    f.write(reinterpret_cast<const char*>(buf.data()), std::streamsize(buf.size()));
    return bool(f);
}

bool MSX::loadState(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    if (!f) return false;
    std::vector<uint8_t> buf(stateSize());
    f.read(reinterpret_cast<char*>(buf.data()), std::streamsize(buf.size()));
    if (!f) return false;
    return loadState(buf.data(), buf.size());
}
