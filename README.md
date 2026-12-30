# EdgePulse Adaptive Monitor

[![Host tests](https://github.com/niketansorte2005-sketch/edgepulse-adaptive-monitor/actions/workflows/ci.yml/badge.svg)](https://github.com/niketansorte2005-sketch/edgepulse-adaptive-monitor/actions/workflows/ci.yml)

[Verified GitHub Actions run](https://github.com/niketansorte2005-sketch/edgepulse-adaptive-monitor/actions/runs/52763967429) · Workflow runs the repository's documented host tests and demo.

**A lightweight, explainable edge-vibration event monitor for small industrial and laboratory equipment.** EdgePulse learns a normal vibration baseline on a microcontroller, detects sustained deviation using fixed-point processing and hysteresis, then sends compact JSON telemetry to a Python reporting tool.

This project was developed from scratch with AI assistance for an electronics/embedded learning portfolio. It is a prototype, not a calibrated vibration instrument, industrial safety device, or production predictive-maintenance solution.

## What makes it useful

- Edge processing: a 32-sample feature avoids sending raw sensor streams.
- Adaptive baseline: eight warmup windows plus guarded fixed-point EWMA handle gradual normal drift.
- Explainable decisions: reported baseline, thresholds, feature and alert state.
- Two-window trigger and three-window recovery avoid single-spike alerts and rapid state chatter.
- Fault adaptation freeze prevents sustained anomalous vibration from becoming the learned normal.
- Host simulation and Python incident analytics run without any hardware.

## Quick start (no hardware)

Install Python 3.9+, a C++11 compiler and Make. No Python packages are needed.

```bash
make test
make demo
```

On Windows with Python and g++ available, the equivalent commands from the repository root are:

```powershell
mkdir build
g++ -std=c++11 -O2 -Wall -Wextra -Werror tests/test_monitor.cpp -o build/test_monitor.exe
.\build\test_monitor.exe
python -m unittest discover -s tests -p "test_*.py" -v
g++ -std=c++11 -O2 -Wall -Wextra -Werror sim/simulate.cpp -o build/simulate.exe
cmd /c "build\simulate.exe > build\telemetry.jsonl"
python tools/report.py build/telemetry.jsonl --output build/report.json
```

The demo produces 27 deterministic windows: 8 calibration, 6 normal, 7 high-vibration, and 6 recovery. The observed report is:

| Metric | Host simulation |
|---|---:|
| Windows | 27 |
| Missing windows | 0 |
| Calibration windows | 8 |
| Alert windows | 8 |
| Peak mean absolute deviation (ADC counts) | 55 |
| Incident | Windows 16–23; recovered |

Inspect `build/report.json` for the incident details.

## Recorded demo results

![Plot of actual simulated feature values, thresholds and alert window](docs/demo/telemetry-demo.png)

*Chart generated from the 27 JSON-lines records produced by the deterministic host simulator. The alert stayed active during windows 16–23 and recovered after the required calm windows.*

- [Recorded synthetic telemetry](docs/demo/telemetry-synthetic.jsonl)
- [Recorded JSON incident report](docs/demo/report.json)

Reproduce with `make demo`. The graph is based on simulator data, not a physical accelerometer recording.

## Architecture

```mermaid
flowchart LR
    A[Analog accelerometer] -->|3.3 V-compatible analog signal| B[ESP32 ADC1]
    B --> C[32-sample window]
    C --> D[Mean absolute deviation]
    D --> E[Warmup and fixed-point baseline]
    E --> F[Hysteresis and alert debounce]
    F -->|JSON Lines at 115200 baud| G[Host telemetry capture]
    G --> H[Python incident report]
    S[Deterministic C++ simulator] --> C
```

Nominal sampling is 100 Hz, so a complete window is about 0.32 s. At each complete window:

1. Remove the window's DC offset and calculate mean absolute deviation in ADC counts.
2. Learn a baseline from the first eight windows. Floor the baseline at five ADC counts to avoid a zero threshold.
3. Compare against an enter threshold of max(3 × baseline, baseline + 12) and a clear threshold of max(2 × baseline, baseline + 6).
4. Trigger after two consecutive high windows. Clear after three consecutive low windows. The adaptive baseline only moves toward normal readings when below the clear threshold and not in alert.
5. Stream the measured feature, baseline, thresholds and state. The host identifies observed incidents, missing windows and stream-ending alerts.

The data path is fully local. No account, cloud service, network access or raw personal data is required.

## Optional ESP32 hardware

See [wiring and setup](docs/HARDWARE.md) for parts, safe low-voltage connections, Arduino setup and hardware calibration. The same C++ monitor implementation is shared by the ESP32 sketch and host tests.

The ESP32 sketch is provided for hardware experimentation. No physical board or ESP32 toolchain was available in the test environment, so neither board compilation nor measured sensor accuracy is claimed.

## Validation

All five C++ test groups and five Python unit tests passed, and the end-to-end simulator → JSON-lines → report demo ran successfully. See [actual test results](docs/TEST_RESULTS.md) for commands and scope.

## Practical applications

- Educational condition-monitoring prototypes for small bench fans or lab motors.
- Exploring sensor drift, sampling, threshold design and edge-to-host communication.
- Building a basis for low-cost IoT telemetry and maintenance-event logging after proper sensor calibration and physical validation.

## Limitations and future scope

The feature is a relative proxy in ADC counts, not RMS acceleration or velocity. Sampling is approximate and aliasing, mounting, sensor orientation and environmental vibration affect results. Baseline warmup must use a known-normal state. Physical validation with labelled measurements is required before deployment. Do not use the prototype to control a motor, shut down equipment or make safety-critical decisions.

Future work: calibrated multi-axis accelerometer support; anti-alias filtering and a quantified jitter budget; FFT-based features; controlled physical fault benchmarks; a local MQTT adapter and dashboard; watchdog and power-budget measurements.

## Project layout

```text
firmware/EdgePulse/EdgePulse.ino    ESP32 serial firmware
firmware/EdgePulse/monitor.h        Portable fixed-point monitoring core
sim/simulate.cpp                    Deterministic host simulator
tools/report.py                     Validated JSON-lines reporting CLI
tests/test_monitor.cpp              C++ assertion tests
tests/test_report.py                Python regression tests
docs/HARDWARE.md                    BOM, wiring and hardware setup
docs/TEST_RESULTS.md                Verified host results and limits
Makefile                            Build/test/demo targets
```

MIT-licensed. See [LICENSE](LICENSE).
