#ifndef EDGEPULSE_MONITOR_H
#define EDGEPULSE_MONITOR_H

#include <stdint.h>
#include <stddef.h>

namespace edgepulse {
constexpr size_t WINDOW_SIZE = 32;
constexpr uint8_t WARMUP_WINDOWS = 8;

struct Reading {
    uint32_t window;
    uint16_t feature;
    uint16_t baseline;
    uint16_t enter_threshold;
    uint16_t clear_threshold;
    bool calibrating;
    bool alert;
};

class Monitor {
public:
    Reading process(const uint16_t (&samples)[WINDOW_SIZE]) {
        uint32_t sum = 0;
        for (size_t i = 0; i < WINDOW_SIZE; ++i) sum += samples[i];
        const int32_t mean = static_cast<int32_t>(sum / WINDOW_SIZE);
        uint32_t deviations = 0;
        for (size_t i = 0; i < WINDOW_SIZE; ++i) {
            const int32_t d = static_cast<int32_t>(samples[i]) - mean;
            deviations += static_cast<uint32_t>(d < 0 ? -d : d);
        }
        const uint16_t feature = static_cast<uint16_t>(deviations / WINDOW_SIZE);
        ++window_;

        if (window_ <= WARMUP_WINDOWS) {
            warmup_sum_ += feature;
            if (window_ == WARMUP_WINDOWS)
                baseline_q8_ = floor_feature(warmup_sum_ / WARMUP_WINDOWS) * 256u;
            return {window_, feature, static_cast<uint16_t>(baseline_q8_ / 256u),
                    0, 0, true, false};
        }

        const uint16_t baseline = static_cast<uint16_t>(baseline_q8_ / 256u);
        const uint16_t enter = maximum(3u * baseline, baseline + 12u);
        const uint16_t clear = maximum(2u * baseline, baseline + 6u);

        if (!alert_) {
            low_count_ = 0;
            if (feature >= enter) {
                if (++high_count_ >= 2) {
                    alert_ = true;
                    high_count_ = 0;
                }
            } else {
                high_count_ = 0;
                // Do not learn from borderline windows. Fixed-point EWMA, alpha=1/16.
                if (feature < clear) {
                    const int32_t target = static_cast<int32_t>(floor_feature(feature) * 256u);
                    baseline_q8_ = static_cast<uint32_t>(
                        static_cast<int32_t>(baseline_q8_) +
                        (target - static_cast<int32_t>(baseline_q8_)) / 16);
                }
            }
        } else {
            high_count_ = 0;
            if (feature <= clear) {
                if (++low_count_ >= 3) {
                    alert_ = false;
                    low_count_ = 0;
                }
            } else {
                low_count_ = 0;
            }
        }

        return {window_, feature, baseline, enter, clear, false, alert_};
    }

private:
    static uint16_t maximum(uint32_t a, uint32_t b) {
        return static_cast<uint16_t>(a > b ? a : b);
    }
    static uint32_t floor_feature(uint32_t x) { return x < 5u ? 5u : x; }
    uint32_t window_ = 0;
    uint32_t warmup_sum_ = 0;
    uint32_t baseline_q8_ = 5u * 256u;
    uint8_t high_count_ = 0;
    uint8_t low_count_ = 0;
    bool alert_ = false;
};
}  // namespace edgepulse
#endif
