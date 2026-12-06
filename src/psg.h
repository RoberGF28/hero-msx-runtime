// AY-3-8910 programmable sound generator
#pragma once
#include <cstdint>
#include <vector>
#include <functional>

struct PSGState {
    uint8_t reg[16];
    uint8_t addr;
    uint16_t toneCnt[3];
    uint8_t toneOut[3];
    uint16_t noiseCnt;
    uint32_t rng;
    uint8_t noiseOut;
    uint32_t envCnt;
    uint8_t envStep, envAttack, envHolding, envVol;
    uint32_t cpuRemainder;   // CPU cycles not yet turned into PSG ticks
    double samplePhase;
    double acc;
    uint32_t accN;
};

class PSG {
public:
    explicit PSG(int sampleRate = 44100);
    void reset();

    void writeAddr(uint8_t v) { s.addr = v & 0x0F; }
    void writeData(uint8_t v);
    uint8_t readData();

    // Advance by the given number of Z80 cycles (3.58 MHz), producing audio samples.
    void run(int cpuCycles);

    std::vector<float> samples;          // produced audio (mono, -1..1); consumer clears it
    std::function<uint8_t(uint8_t)> readPortA;   // arg = reg 15 value; returns joystick bits
    float volume = 0.6f;
    PSGState s;

private:
    int rate;
    double dcLast = 0, dcOut = 0;
    void tick();
    float output();
};
