# Ping-Pong Ball Launcher

[![CI](https://github.com/<user>/pingpong-launcher/actions/workflows/ci.yml/badge.svg)](https://github.com/<user>/pingpong-launcher/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)

Training launcher for table tennis balls, controlled by an ESP32 running FreeRTOS, with adjustable ball speed, a 3x3 grid of target zones and a Wi-Fi control application.

<!-- TODO: add a photo or CAD render -->
![Launcher render](docs/img/launcher.png)

## Target specifications

These are design targets. None of them has been measured yet (see [Status](#status-and-roadmap)).

| Parameter | Target |
|---|---|
| Ball speed | 4 to 15 m/s, adjustable |
| Target zones | 9 (3x3 grid) |
| Feed rate | 60 balls/min |
| Hopper capacity | 130 balls |
| Reliability | fewer than 1 jam per 500 shots |
| Tilt range | ±45° |
| Control | Wi-Fi application |

## Architecture

The firmware reuses the object-oriented modules of my ESP32 autopilot (parameter store, flash storage, OTA updates), with Wi-Fi in place of the 4G link. Hardware access goes through abstract interfaces, so the logic can be unit tested on a PC without the ESP32.

```
                 +-------------------+
 Wi-Fi app <---> |     WifiLink      |
                 +---------+---------+
                           | commands
                 +---------v---------+      +-----------+
                 |  Launcher logic   |<---->|  Params   |
                 |  (zone, speed)    |      |  (flash)  |
                 +--+------+------+--+      +-----------+
                    |      |      |         +-----------+
          +---------v+  +--v-----+ +-v------+    Ota    |
          | EscDriver|  |Stepper | |Tmc2209 +-----------+
          | (2x PWM) |  |Axis x2 | |Config  |
          +----------+  +--------+ +--------+
                 ^            ^
                 |  hal/ interfaces (IPwmOutput, IStepDir, IUart, ...)
                 +--- ESP32 implementation / native test doubles
```

FreeRTOS tasks (planned layout, to be updated as the firmware is written):

| Task | Role |
|---|---|
| `ControlTask` | wheel speed, pan/tilt motion, ramps |
| `LinkTask` | Wi-Fi, command parsing, telemetry |
| `FeedTask` | ball feed timing |

## Hardware and pinout

| Function | Part | ESP32 pins |
|---|---|---|
| Launch wheel 1 | D2826 930 KV brushless + 40 A ESC | GPIO 18 (PWM) |
| Launch wheel 2 | D2826 930 KV brushless + 40 A ESC | GPIO 19 (PWM) |
| Tilt axis | NEMA 14 + A4988 | STEP 14, DIR 27, EN 26 |
| Pan axis | NEMA 17 + TMC2209 (UART config) | STEP 25, DIR 33, EN 32 |
| Power | Mean Well LRS-200-24, buck converters (24 V, 22 V, 5 V) | n/a |

<!-- TODO: add the TMC2209 UART pins once fixed -->
Wiring diagram: [docs/wiring.md](docs/wiring.md).

## Sizing

<!-- TODO: fill in with the inertia calculations -->
Motor selection is based on the inertia calculations in [docs/sizing.md](docs/sizing.md).

| Item | Value | Note |
|---|---|---|
| Launch wheel inertia | TODO | |
| Pan axis load inertia | TODO | |
| Tilt axis load inertia | TODO | |
| Required torque | TODO | |

## Build and flash

Requires [PlatformIO](https://platformio.org/).

```bash
git clone https://github.com/<user>/pingpong-launcher.git
cd pingpong-launcher

# Wi-Fi credentials and OTA URL (never committed)
cp include/secrets.example.h include/secrets.h
# edit include/secrets.h

pio run -e esp32                  # build
pio run -e esp32 -t upload        # flash
pio device monitor                # serial monitor
```

## Tests

Unit tests use Unity and run on the PC with the `native` environment.

```bash
pio test -e native
```

Covered logic: acceleration ramps, zone to pan/tilt conversion, ball speed to PWM conversion.

## Status and roadmap

Current state: design complete, firmware in progress.

Done:
- [x] Mechanical and electrical design

Not done yet:
- [ ] ESC PWM driver
- [ ] Stepper acceleration ramps
- [ ] TMC2209 UART configuration
- [ ] Bench calibration (zone to angle table)
- [ ] Feed rate test (60 balls/min)
- [ ] Jam test (target: fewer than 1 per 500 shots)
- [ ] Wi-Fi control application

No performance figure is claimed until it has been measured on the bench.

## Contributing

One branch per feature (`feat/esc-driver`, `feat/stepper-ramps`), [Conventional Commits](https://www.conventionalcommits.org/) (`feat:`, `fix:`, `test:`, `docs:`, `ci:`), merge through pull request.

## License

[MIT](LICENSE)
