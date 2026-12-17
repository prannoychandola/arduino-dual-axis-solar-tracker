# Arduino Uno Dual-Axis Solar Tracker

[![CI](https://github.com/prannoychandola/arduino-dual-axis-solar-tracker/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/prannoychandola/arduino-dual-axis-solar-tracker/actions/workflows/ci.yml)

An embedded C++ control prototype for Arduino Uno that compares four directional light readings and adjusts two servo axes toward the brighter side. It separates the hardware-independent tracking decision from sensor acquisition and servo actuation, making the controller testable on a host computer.

**Status:** firmware and host regression checks are implemented. A physical installation, electrical schematic, and quantified energy-yield improvement have not been verified.

![Conceptual sensor signal paths and servo outputs](solar-tracker-wiring.svg)

## How the tracking logic works

The sketch reads four directional light values and averages them in pairs:

- Left side versus right side determines the horizontal correction.
- Top side versus bottom side determines the vertical correction.

When the difference on an axis is greater than the configured deadband, the corresponding servo moves by one small step toward the brighter side. Small differences are ignored to reduce jitter. The angle limits prevent the servos from moving beyond the configured range.

The two axes are adjusted independently, so the panel can correct its horizontal and vertical direction during the same update.

## Hardware interfaces and wiring limits

The sketch's configured interface is:

| Component/interface | Pin | Role in the sketch |
| --- | --- | --- |
| Top-left light reading | A0 | Left/right and top/bottom comparison |
| Top-right light reading | A1 | Left/right and top/bottom comparison |
| Bottom-left light reading | A2 | Left/right and top/bottom comparison |
| Bottom-right light reading | A3 | Left/right and top/bottom comparison |
| Azimuth servo signal | D9 | Horizontal position |
| Elevation servo signal | D10 | Vertical tilt |

The repository does not specify light-sensor part numbers, divider resistor values, servo models, panel mechanics, or a measured power budget. The SVG is a signal-flow overview, not a complete electrical schematic or bill of materials. Provide each analog input with a sensor/module output within the Uno's allowed input range; a bare LDR needs a suitable divider circuit. Power both servos from a supply sized for their load and connect that supply's ground to Arduino GND. Do not assume the Uno's 5 V pin can power both servos safely.

## Calibration and first movement

1. Keep the panel linkage unloaded. Power the board and let setup command both servos to `START_ANGLE` (90° by default); mount each servo horn so the panel is centered at that position.
2. Confirm the four sensor outputs change with light and that A0–A3 match the physical top-left, top-right, bottom-left, and bottom-right positions.
3. Illuminate or shade one side at a time. If an axis moves away from the brighter side, set its `REVERSE_*` flag to `true`.
4. Set `MIN_ANGLE` and `MAX_ANGLE` to the safe travel range of the actual mount. Keep `START_ANGLE` inside that range.
5. Use the 9600-baud Serial Monitor to observe the paired readings and angles. Increase `LIGHT_DEADBAND` if sensor noise causes hunting; tune using your actual sensor and light conditions.

These steps are a calibration procedure, not a recorded test result. The repository contains no physical build photos or solar-output measurements, so it makes no claims about energy gains or field performance.

## Sketch

Open [arduino-dual-axis-solar-tracker.ino](arduino-dual-axis-solar-tracker.ino) in the Arduino IDE, select **Arduino Uno**, and upload the sketch.

The default sketch pin mapping is:

- Directional light readings: A0-A3
- Horizontal and vertical servo signals: D9 and D10

Change the pin constants near the top of the sketch if your setup uses different pins. The code uses Arduino's built-in `Servo.h` library.

## Default configuration

| Constant | Default | Purpose |
| --- | ---: | --- |
| `SAMPLES_PER_SENSOR` | 4 | Average ADC readings per sensor |
| `START_ANGLE` | 90° | Initial center position |
| `MIN_ANGLE` / `MAX_ANGLE` | 10° / 170° | Configured travel bounds; calibrate to actual linkage |
| `LIGHT_DEADBAND` | 35 ADC counts | Suppress small directional differences |
| `ANGLE_STEP` | 1° | Movement per correction |
| `UPDATE_INTERVAL_MS` | 50 ms | Control update interval |
| `SERIAL_INTERVAL_MS` | 250 ms | Limit diagnostic output frequency |
| `MIN_MEAN_LIGHT` | 0 (disabled) | Optional low-light hold; requires calibration |

The sketch uses one averaged four-sensor snapshot for both axes and compile-time checks for invalid tuning settings. The shared tracking function is in [tracker_logic.h](tracker_logic.h), with host regression coverage in [tests/test_tracker_logic.cpp](tests/test_tracker_logic.cpp).

## Tuning

- Set `LIGHT_DEADBAND` higher if the panel jitters around a centered position; lower it if it does not react to small light differences.
- Set `REVERSE_AZIMUTH` or `REVERSE_ELEVATION` to `true` if an axis moves away from the brighter direction.
- Adjust `MIN_ANGLE`, `MAX_ANGLE`, and `START_ANGLE` to suit the panel's movement range and starting position.
- Increase `ANGLE_STEP` for faster, larger corrections; decrease it for finer movement.
- Open the Serial Monitor at 9600 baud to view the directional readings and current angles while tuning.

## Tracking cycle

```text
Read directional light values
          ↓
Compare left/right and top/bottom averages
          ↓
Ignore differences within the deadband
          ↓
Move each axis one step toward its brighter side
          ↓
Repeat
```

## Tests and build checks

The axis decision is in `tracker_logic.h`, a small hardware-independent function used by the sketch.

Compile and run its host tests with a C++11 compiler:

```bash
g++ -std=c++11 -Wall -Wextra -Werror -pedantic tests/test_tracker_logic.cpp -o test-tracker-logic
./test-tracker-logic
```

GitHub Actions runs those tests and compiles `arduino-dual-axis-solar-tracker.ino` for Arduino Uno using the official `arduino/compile-sketches` action. A successful compile verifies the code and library interface; it does not verify sensor wiring, servo direction, mechanical travel, or outdoor performance.

## Project status

This is a learning prototype demonstrating Arduino-based sunlight sensing and independent dual-axis servo corrections. The repository has a sketch and conceptual signal-flow diagram, but no verified component bill of materials, physical build photos, calibration log, or measured energy output. Do not interpret the code demo as an experimentally validated solar-yield improvement.

**Sampling and bounds:** Each update averages four ADC readings per sensor and reuses that one four-sensor snapshot for both axes. The control function clamps an out-of-range angle even under balanced light. Host regression tests cover these limits; physical behavior still requires calibration and testing on the actual mount.

**Optional low-light hold:** Calibrate `MIN_MEAN_LIGHT` on the installed sensor circuit before enabling it (default zero disables the guard). The policy holds existing angles below the configured mean ADC reading; it does not claim to determine nightfall. Diagnostic serial output is capped separately to avoid repeatedly delaying the control cycle. Compile-time checks reject invalid pin-independent tuning settings; host tests exercise a grid of ADC readings, directions and angles.
