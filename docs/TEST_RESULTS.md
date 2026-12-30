# Verification record

Test date: 30 December 2026. Host environment: C++ compiler g++ 14.2.0, Python 3.12.16. The implementation and tests are original, written with AI assistance.

## Commands executed

```bash
make test
make demo
```

Both exited successfully. The C++ compiler used `-std=c++11 -O2 -Wall -Wextra -Werror`.

### C++ assertion groups (5/5 passed)

| Group | Verified behavior |
|---|---|
| Baseline and DC offset | Normal feature and threshold values, DC-offset rejection |
| Trigger and recovery | Isolated spikes ignored, two consecutive highs trigger, three lows clear |
| Floor and freeze | Zero baseline floor; sustained fault cannot shift baseline |
| Normal adaptation | Gradual feature drift tracked below clear threshold |
| Large signal | Feature computed for near-maximum 12-bit ADC swing |

### Python unit tests (5/5 passed)

CLI file/report generation and overwrite protection; empty stream; gaps splitting incidents; invalid records and event types; recovery incident boundaries and peak.

### Integration result

C++ simulator emitted 27 JSON-lines records. Python parsed them and reported 27 observed windows, 0 missing, 8 calibration windows, 8 alert windows, mean feature 20.407 ADC counts, peak 55 ADC counts, and one incident spanning windows 16–23 with recovered termination.

## What was not verified

No ESP32-specific compile, physical assembly, actual sensor capture, ADC calibration, quantitative sample timing, power usage or real fault classification was tested. No real-world performance or safety certification is claimed.
