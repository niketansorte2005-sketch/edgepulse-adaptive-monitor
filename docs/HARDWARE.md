# Prototype hardware setup

## Bill of materials

| Item | Quantity | Notes |
|---|---:|---|
| Classic ESP32 DevKit with USB | 1 | GPIO34 ADC1 input, 3.3 V logic |
| ADXL335-compatible analog accelerometer breakout | 1 | Use a module confirmed to accept 3.3 V power and output no more than 3.3 V |
| Jumper wires | 3 | Supply, ground, one analog output |
| USB cable | 1 | Data cable |
| Small breadboard | 1 | Optional, keep wiring short |

## Wiring (power off)

| Accelerometer breakout | Classic ESP32 DevKit |
|---|---|
| 3.3 V-compatible supply input | 3V3 |
| GND | GND |
| Analog X output | GPIO34 (ADC1) |

Check the particular board's labels and datasheet first. Do not connect a 5 V signal, external motor supply or mains circuit to the ESP32 input. Use a secured sensor on a small low-voltage laboratory setup and keep fingers/wires away from moving equipment. The prototype only observes vibration and does not control any equipment.

## Firmware

1. Install Arduino IDE and the official ESP32 board package using the Arduino Boards Manager; select the board matching your ESP32 DevKit.
2. Open `firmware/EdgePulse/EdgePulse.ino` (keep `monitor.h` beside it).
3. Connect the USB cable, select the correct serial port, compile and upload.
4. Open the serial monitor at 115200 baud. Reset the ESP32 while the sensor is in a known normal state. The first eight windows calibrate the baseline.
5. Inspect serial JSON records. If capturing to a text file, keep only complete JSON-lines telemetry records, then run `python tools/report.py capture.jsonl`. Reboots reset window numbers; keep each boot session in a separate file.
6. Try a small controlled change in vibration and compare the reported feature and alert states. Do not interpret the thresholds as calibrated acceleration or safety limits.

The target sketch uses 12-bit ADC readings and samples at nominal 100 Hz. The ADC transfer curve, electrical noise and hardware timing have not been measured. Check clipping, stability and sensor orientation before drawing conclusions; the portable core is verified in host simulation, not on physical hardware.
