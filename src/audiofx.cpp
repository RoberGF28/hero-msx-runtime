// A small Schroeder/Moorer reverb (4 damped comb filters + 2 allpasses per
// channel). The left and right channels use slightly different delay lengths,
// which makes the reverb tail wide while the dry sound stays centred.
#include "audiofx.h"
#include <algorithm>
#include <cmath>

namespace {
// Delay lengths in samples at 44.1 kHz.
const int COMB_DELAYS[4] = {1116, 1188, 1277, 1356};
const int ALLPASS_DELAYS[2] = {556, 441};
const int STEREO_SPREAD = 23;
const float FEEDBACK = 0.80f;   // room size: a fairly large cave
const float DAMP = 0.40f;       // high frequencies fade faster, like rock walls
const float ALLPASS_GAIN = 0.5f;
const float LOWPASS_HZ = 9000.0f;
}

AudioFX::AudioFX(int sampleRate) : rate(sampleRate) { reset(); }

void AudioFX::reset() {
    double scale = rate / 44100.0;
    for (int ch = 0; ch < 2; ch++) {
        for (int i = 0; i < 4; i++) {
            combs[ch][i].buf.assign(size_t((COMB_DELAYS[i] + ch * STEREO_SPREAD) * scale), 0.0f);
            combs[ch][i].pos = 0;
            combs[ch][i].store = 0;
        }
        for (int i = 0; i < 2; i++) {
            allpasses[ch][i].buf.assign(size_t((ALLPASS_DELAYS[i] + ch * STEREO_SPREAD) * scale), 0.0f);
            allpasses[ch][i].pos = 0;
        }
    }
    lp = 0;
}

void AudioFX::process(const float* mono, int n, std::vector<float>& out) {
    out.reserve(out.size() + size_t(n) * 2);
    if (!enabled) {
        for (int i = 0; i < n; i++) out.push_back(mono[i]), out.push_back(mono[i]);
        return;
    }
    const float a = 1.0f - std::exp(-2.0f * 3.14159265f * LOWPASS_HZ / float(rate));
    const float wet = std::clamp(amount, 0.0f, 1.0f);
    for (int i = 0; i < n; i++) {
        lp += a * (mono[i] - lp);
        float dry = lp;
        float in = dry * 0.25f;
        float side[2];
        for (int ch = 0; ch < 2; ch++) {
            float sum = 0;
            for (Comb& c : combs[ch]) {
                float y = c.buf[c.pos];
                c.store = y * (1.0f - DAMP) + c.store * DAMP;
                c.buf[c.pos] = in + c.store * FEEDBACK;
                if (++c.pos == c.buf.size()) c.pos = 0;
                sum += y;
            }
            for (Allpass& ap : allpasses[ch]) {
                float b = ap.buf[ap.pos];
                ap.buf[ap.pos] = sum + b * ALLPASS_GAIN;
                if (++ap.pos == ap.buf.size()) ap.pos = 0;
                sum = b - sum;
            }
            side[ch] = sum;
        }
        out.push_back(std::clamp(dry + side[0] * wet, -1.0f, 1.0f));
        out.push_back(std::clamp(dry + side[1] * wet, -1.0f, 1.0f));
    }
}
