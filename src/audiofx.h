// Audio post-processing: turns the mono PSG output into stereo with a gentle
// low-pass (softens the harsh square-wave edges) and a cave-like reverb.
#pragma once
#include <vector>

class AudioFX {
public:
    explicit AudioFX(int sampleRate = 44100);
    void reset();

    bool enabled = true;
    float amount = 0.22f;   // reverb wet level, 0..1

    // Appends interleaved stereo (L, R) for n mono samples to out.
    void process(const float* mono, int n, std::vector<float>& out);

private:
    struct Comb {
        std::vector<float> buf;
        size_t pos = 0;
        float store = 0;
    };
    struct Allpass {
        std::vector<float> buf;
        size_t pos = 0;
    };
    Comb combs[2][4];
    Allpass allpasses[2][2];
    float lp = 0;
    int rate;
};
