#include "monitor.h"

// Classic ESP32 DevKit, ADC1 GPIO34. Supply analog sensor with 3.3 V.
constexpr int SENSOR_PIN = 34;
constexpr uint32_t SAMPLE_PERIOD_US = 10000;  // nominal 100 Hz
edgepulse::Monitor monitor;
uint16_t samples[edgepulse::WINDOW_SIZE];
size_t sample_count = 0;
uint32_t next_sample;

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);
  next_sample = micros();
}

void loop() {
  uint32_t now = micros();
  if (static_cast<int32_t>(now - next_sample) < 0) return;
  // Re-anchor if work overruns the schedule; avoid artificial catch-up bursts.
  next_sample += SAMPLE_PERIOD_US;
  if (static_cast<int32_t>(now - next_sample) >= 0) next_sample = now + SAMPLE_PERIOD_US;
  samples[sample_count++] = static_cast<uint16_t>(analogRead(SENSOR_PIN));
  if (sample_count != edgepulse::WINDOW_SIZE) return;
  sample_count = 0;
  const auto r = monitor.process(samples);
  Serial.printf("{\"window\":%lu,\"feature\":%u,\"baseline\":%u,"
                "\"enter_threshold\":%u,\"clear_threshold\":%u,"
                "\"calibrating\":%s,\"alert\":%s}\n",
                static_cast<unsigned long>(r.window),
                static_cast<unsigned>(r.feature), static_cast<unsigned>(r.baseline),
                static_cast<unsigned>(r.enter_threshold), static_cast<unsigned>(r.clear_threshold),
                r.calibrating ? "true" : "false", r.alert ? "true" : "false");
}
