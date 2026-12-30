#include <iostream>
#include "../firmware/EdgePulse/monitor.h"

static void emit(edgepulse::Monitor& m, int amplitude) {
    uint16_t samples[edgepulse::WINDOW_SIZE];
    for (size_t i = 0; i < edgepulse::WINDOW_SIZE; ++i)
        samples[i] = static_cast<uint16_t>(2048 + (i % 2 ? amplitude : -amplitude));
    const auto r = m.process(samples);
    std::cout << "{\"window\":" << r.window << ",\"feature\":" << r.feature
              << ",\"baseline\":" << r.baseline << ",\"enter_threshold\":" << r.enter_threshold
              << ",\"clear_threshold\":" << r.clear_threshold
              << ",\"calibrating\":" << (r.calibrating ? "true" : "false")
              << ",\"alert\":" << (r.alert ? "true" : "false") << "}\n";
}
int main() {
    edgepulse::Monitor m;
    for (int i = 0; i < 8; ++i) emit(m, 8);
    for (int i = 0; i < 6; ++i) emit(m, 9);
    for (int i = 0; i < 7; ++i) emit(m, 55);
    for (int i = 0; i < 6; ++i) emit(m, 8);
}
