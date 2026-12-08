// MSX1 machine: slots, RAM, PPI (keyboard), VDP, PSG and a small built-in
// replacement BIOS (no copyrighted system ROM required).
#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include <set>
#include "z80.h"
#include "vdp.h"
#include "psg.h"

class MSX : public Z80Bus {
public:
    static const int CYCLES_PER_LINE = 228;   // 3.579545 MHz / 59.92 Hz / 262 lines

    MSX();
    bool loadROM(const std::string& path, std::string& err);
    void reset();
    void runFrame();

    // Z80Bus
    uint8_t read(uint16_t a) override;
    void write(uint16_t a, uint8_t v) override;
    uint8_t in(uint16_t port) override;
    void out(uint16_t port, uint8_t v) override;

    // Input. Keyboard matrix: 11 rows, bit = 0 when pressed (MSX convention).
    uint8_t keyMatrix[11];
    void setKey(int row, int bit, bool down);
    // Joystick: bit0 up, 1 down, 2 left, 3 right, 4 trigger A, 5 trigger B (1 = pressed)
    uint8_t joy[2] = {0, 0};

    const uint8_t* ramData() const { return ram; }
    void pokeRam(uint16_t a, uint8_t v) { ram[a] = v; }   // front-end helpers (assists)
    bool saveState(const std::string& path);
    bool loadState(const std::string& path);
    // In-memory snapshots (same layout as the files), used by rewind and save slots.
    size_t stateSize() const;
    void saveState(std::vector<uint8_t>& out) const;
    bool loadState(const uint8_t* data, size_t size);

    Z80 cpu;
    VDP vdp;
    PSG psg;

    bool traceBios = false;
    long traceCount = 0;   // debug: print this many executed instructions
    std::set<uint16_t> unknownBiosCalls;

private:
    uint8_t bios[0x8000];
    std::vector<uint8_t> rom;
    uint8_t ram[0x10000];
    uint8_t primarySlot;
    uint8_t ppiC;
    uint16_t initAddr = 0;
    long long cycleDebt = 0;
    bool trap[0x200];

    void buildBios();
    bool slotRead(int slot, uint16_t a, uint8_t& v);
    void slotWrite(int slot, uint16_t a, uint8_t v);
    void hle(uint16_t pc);
    void hleRet();
    void setScreenMode(int mode);
    uint8_t stick(int n);
};
