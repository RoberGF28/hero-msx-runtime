#include "psg.h"
#include <cstring>
#include <cmath>

static const float VOL[16] = {
    0.0f, 0.0137f, 0.0205f, 0.0291f, 0.0423f, 0.0618f, 0.0847f, 0.1369f,
    0.1691f, 0.2647f, 0.3527f, 0.4499f, 0.5704f, 0.6873f, 0.8482f, 1.0f,
};

// PSG tick = 16 PSG clocks = 32 Z80 clocks
static const double TICK_RATE = 3579545.0 / 32.0;

double PSG::Biquad::run(double x) {
    double y = b0 * x + z1;
    z1 = b1 * x - a1 * y + z2;
    z2 = b2 * x - a2 * y;
    return y;
}

PSG::PSG(int sampleRate) : rate(sampleRate) {
    // Butterworth low-pass, 4th order (two sections), at about 15 kHz on the tick-rate signal.
    const double fc = 15000.0, Q[2] = {0.54119610, 1.30656296};
    const double w = 2.0 * 3.14159265358979 * fc / TICK_RATE, cw = std::cos(w), sw = std::sin(w);
    for (int i = 0; i < 2; i++) {
        double alpha = sw / (2.0 * Q[i]), a0 = 1.0 + alpha;
        lp[i].b0 = (1.0 - cw) / 2.0 / a0;
        lp[i].b1 = (1.0 - cw) / a0;
        lp[i].b2 = (1.0 - cw) / 2.0 / a0;
        lp[i].a1 = -2.0 * cw / a0;
        lp[i].a2 = (1.0 - alpha) / a0;
    }
    reset();
}

void PSG::reset() {
    std::memset(&s, 0, sizeof(s));
    s.rng = 1;
    s.reg[7] = 0xFF;
    s.reg[14] = 0xFF;
    samples.clear();
    for (Biquad& b : lp) b.z1 = b.z2 = 0;
}

void PSG::writeData(uint8_t v) {
    static const uint8_t mask[16] = {0xFF, 0x0F, 0xFF, 0x0F, 0xFF, 0x0F, 0x1F, 0xFF,
                                     0x1F, 0x1F, 0x1F, 0xFF, 0xFF, 0x0F, 0xFF, 0xFF};
    int r = s.addr;
    s.reg[r] = v & mask[r];
    if (r == 13) {
        s.envStep = 0;
        s.envCnt = 0;
        s.envHolding = 0;
        s.envAttack = (v & 4) ? 1 : 0;
        s.envVol = s.envAttack ? 0 : 15;
    }
}

uint8_t PSG::readData() {
    if (s.addr == 14) return readPortA ? readPortA(s.reg[15]) : 0xFF;
    return s.reg[s.addr];
}

void PSG::tick() {
    for (int c = 0; c < 3; c++) {
        int period = s.reg[c * 2] | (s.reg[c * 2 + 1] << 8);
        if (period == 0) period = 1;
        if (++s.toneCnt[c] >= period) { s.toneCnt[c] = 0; s.toneOut[c] ^= 1; }
    }
    int np = s.reg[6] ? s.reg[6] : 1;
    if (++s.noiseCnt >= np * 2) {
        s.noiseCnt = 0;
        uint32_t bit = (s.rng ^ (s.rng >> 3)) & 1;
        s.rng = (s.rng >> 1) | (bit << 16);
        s.noiseOut = s.rng & 1;
    }
    uint32_t ep = s.reg[11] | (s.reg[12] << 8);
    if (ep == 0) ep = 1;
    if (!s.envHolding && ++s.envCnt >= ep) {
        s.envCnt = 0;
        if (++s.envStep >= 16) {
            uint8_t shape = s.reg[13];
            if (!(shape & 8)) {
                s.envHolding = 1;
                s.envVol = 0;
                return;
            }
            if (shape & 1) {
                s.envHolding = 1;
                if (shape & 2) s.envAttack ^= 1;
                s.envVol = s.envAttack ? 15 : 0;
                return;
            }
            if (shape & 2) s.envAttack ^= 1;
            s.envStep = 0;
        }
        s.envVol = s.envAttack ? s.envStep : 15 - s.envStep;
    }
}

float PSG::output() {
    float sum = 0;
    uint8_t mix = s.reg[7];
    for (int c = 0; c < 3; c++) {
        int t = s.toneOut[c] | ((mix >> c) & 1);
        int n = s.noiseOut | ((mix >> (c + 3)) & 1);
        if (!(t & n)) continue;
        uint8_t v = s.reg[8 + c];
        sum += (v & 0x10) ? VOL[s.envVol] : VOL[v & 0x0F];
    }
    return sum / 3.0f;
}

void PSG::run(int cpuCycles) {
    s.cpuRemainder += cpuCycles;
    while (s.cpuRemainder >= 32) {
        s.cpuRemainder -= 32;
        tick();
        double o = output();
        if (clean) o = lp[1].run(lp[0].run(o));
        s.acc += o;
        s.accN++;
        s.samplePhase += rate;
        if (s.samplePhase >= TICK_RATE) {
            s.samplePhase -= TICK_RATE;
            double v = s.acc / s.accN;
            s.acc = 0;
            s.accN = 0;
            // DC-blocking high-pass filter
            dcOut = v - dcLast + 0.995 * dcOut;
            dcLast = v;
            samples.push_back(float(dcOut) * volume);
        }
    }
}
