#include <cassert>
#include <iostream>
#include "../firmware/EdgePulse/monitor.h"

edgepulse::Reading apply(edgepulse::Monitor& m, int amplitude, int offset = 2048) {
    uint16_t samples[edgepulse::WINDOW_SIZE];
    for (size_t i = 0; i < edgepulse::WINDOW_SIZE; ++i)
        samples[i] = static_cast<uint16_t>(offset + (i % 2 ? amplitude : -amplitude));
    return m.process(samples);
}

void warmup(edgepulse::Monitor& m, int amplitude = 8) {
    for (int i = 0; i < 8; ++i) {
        auto r = apply(m, amplitude);
        assert(r.calibrating && !r.alert && r.window == static_cast<uint32_t>(i + 1));
    }
}

int main() {
    {
        edgepulse::Monitor m;
        warmup(m);
        auto r = apply(m, 8, 1000);
        assert(r.feature == 8 && !r.calibrating && r.baseline == 8 && !r.alert);
        assert(r.enter_threshold == 24 && r.clear_threshold == 16);
        std::cout << "PASS baseline and DC-offset rejection\n";
    }
    {
        edgepulse::Monitor m; warmup(m);
        assert(!apply(m, 50).alert);
        assert(!apply(m, 8).alert);
        assert(!apply(m, 50).alert);
        assert(apply(m, 50).alert);
        assert(apply(m, 8).alert);
        assert(apply(m, 8).alert);
        assert(apply(m, 40).alert);
        assert(apply(m, 8).alert);
        assert(apply(m, 8).alert);
        assert(!apply(m, 8).alert);
        std::cout << "PASS two-window trigger and three-window recovery\n";
    }
    {
        edgepulse::Monitor m; warmup(m, 0);
        auto r = apply(m, 0);
        assert(r.baseline == 5 && !r.alert);
        assert(!apply(m, 60).alert);
        assert(apply(m, 60).alert);
        for (int i = 0; i < 20; ++i) assert(apply(m, 60).baseline == 5);
        std::cout << "PASS zero-baseline floor and fault adaptation freeze\n";
    }
    {
        edgepulse::Monitor m; warmup(m, 8);
        for (int i = 0; i < 64; ++i) assert(!apply(m, 12).alert);
        auto r = apply(m, 12);
        assert(r.baseline >= 11 && r.baseline <= 12);
        std::cout << "PASS gradual normal drift adaptation\n";
    }
    {
        edgepulse::Monitor m; warmup(m);
        assert(apply(m, 2047).feature == 2047);
        assert(apply(m, 2047).alert);
        std::cout << "PASS maximum 12-bit-range signal\n";
    }
}
