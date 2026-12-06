#include "rewind.h"

// The newest snapshot is always the machine's current state (it is pushed
// right after each emulated frame), so stepping back drops it and loads the
// one before. That one stays in the buffer as the new "current" state.

void Rewind::setCapacity(int frames) {
    ring.assign(size_t(frames > 1 ? frames : 1) + 1, {});   // +1 for the current frame
    head = count = 0;
}

void Rewind::push(const MSX& msx) {
    if (ring.empty()) return;
    msx.saveState(ring[size_t(head)]);   // reuses the slot's memory after the first lap
    head = (head + 1) % int(ring.size());
    if (count < int(ring.size())) count++;
}

bool Rewind::pop(MSX& msx) {
    if (count < 2) return false;
    const int n = int(ring.size());
    head = (head - 1 + n) % n;   // drop the current frame
    count--;
    const std::vector<uint8_t>& s = ring[size_t((head - 1 + n) % n)];
    if (!msx.loadState(s.data(), s.size())) return false;
    msx.vdp.redraw();
    return true;
}
