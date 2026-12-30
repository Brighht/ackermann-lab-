# Ackermann Lab

[![C++](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=c%2B%2B)](https://github.com/Brighht/ackermann-lab-)
[![Build](https://img.shields.io/badge/build-CMake-064F8C?logo=cmake)](https://github.com/Brighht/ackermann-lab-/blob/main/CMakeLists.txt)
![Status](https://img.shields.io/badge/status-in%20development-orange)

A hands-on autonomous vehicle project built around a **standard Ackermann-steering chassis, Raspberry Pi 5, Arduino Uno, and C++**.

The goal is to build the control stack in small, testable layers: represent a requested vehicle motion, constrain it to allowed values, serialize it as a line of text, then connect that software to the Raspberry Pi, Arduino, steering servo, motor controller, and sensors.

> **Current status:** the desktop C++ command path validates, serializes, and checks one example. An Arduino sketch now buffers newline-terminated serial input and parses the `CMD` fields. Standalone I2C drive motor control has been demonstrated on hardware (December 21, 2026). Independent serial-controlled steering was demonstrated on December 23, 2026. On December 29, 2026, a unified Arduino controller for manual drive and steering commands was tested successfully by the project author. Pi-to-Arduino communication, structured parser integration, steering calibration, permanent wiring validation and safety monitoring remain pending.

## Why this project exists

Rather than treating the Raspberry Pi and Arduino as a collection of disconnected experiments, this project is structured as a small robotics system:

```text
High-level logic
      │
      ▼
VehicleCommand
      │
      ▼
Validation / safety limits
      │
      ▼
Command serialization
      │
      ▼
Raspberry Pi 5
      │  serial communication
      ▼
Arduino Uno
      │
      ├── steering servo
      ├── motor controller
      └── sensors
```

The Raspberry Pi is intended to handle higher-level computation while the Arduino handles low-level hardware I/O and control.

## What works today

The repository currently contains a working C++17/CMake project with:

- a `VehicleCommand` data structure for speed and steering requests;
- command validation using `std::clamp`;
- speed limited to `[-1.0, 1.0]`;
- steering angle limited to `[-25°, 25°]`;
- `serializeCommand`, which formats a command as `CMD,<speed>,<steeringAngle>` followed by a newline;
- an executable that validates a sample, serializes the safe command, and prints `PASS` when the string matches the expected line.

For example, the current test command requests:

```text
speed = -2.5
steeringAngle = 32.5°
```

and the validation layer constrains it to:

```text
speed = -1.0
steeringAngle = 25.0°
```

The safe example is encoded as `CMD,-1,25\n`. `CMD` identifies the message, commas separate the fields, and the newline terminates the line. The desktop example generates the string locally; it does not yet send it to the Arduino.

Validation is a separate step so later code can request a motion without being responsible for enforcing the vehicle's allowed command range.

## Hardware milestone — December 21, 2026

Independent Arduino I2C motor control is now working. The standalone sketch detects the motor driver at address 0x34, configures motor type 3 and encoder polarity 0, and sends four signed speed values to register 51. Motors are connected to M1 and M3.

- Forward command: `{30, 0, -30, 0}`
- Stop command: `{0, 0, 0, 0}`
- Test: one forward command, 1,000 ms delay, then stop.
- Error handling: transmission status checks, readiness flags and up to three stop retries.

**Observed result:** the vehicle moved forward and stopped after approximately one second. Two successful command sequences were recorded in the serial monitor:

```text
17:14:07.350 -> Motor driver detected
17:14:09.334 -> Motor configuration successful
17:14:09.404 -> Forward command successful
17:14:10.345 -> Stop command successful
17:16:47.738 -> System Initialized
17:16:47.922 -> Motor driver detected
17:16:49.938 -> Motor configuration successful
17:16:49.971 -> Forward command successful
17:16:50.917 -> Stop command successful
```

[Standalone motor test firmware](arduino/motor_control_test/motor_control_test.ino)

[Watch the independent drive-test video](https://brighht.github.io/ackermann-motor-test.mp4).

The normal movement/stop sequence was physically verified; communication-failure recovery, exact speed, and automatic driver timeout have not been validated. A successful I2C status is not proof of physical motion or stopping. The sketch starts its movement test automatically after initialization, including after reset. Test only with wheels raised, verified supply voltage and an accessible motor-power disconnect.

## Hardware milestone — December 23, 2026: steering

Independent steering actuation was demonstrated with an Arduino Uno, LD-1501MG steering servo and Hobbywing UBEC. The Arduino accepted single-character serial commands and issued servo position commands on digital pin 12.

- Nominal 5 V converter setting: **5.24 V** measured unloaded.
- Nominal 6 V setting: **6.07–6.08 V** measured unloaded.
- Common ground confirmed by continuity testing with supplies disconnected.
- Left, center and right commands tested; physical steering movement observed.

[Watch the steering demonstration](https://brighht.github.io/ackermann-steering-test.mp4) · [View portfolio](https://brighht.github.io/)

![Side view of the prototype](https://brighht.github.io/ackermann-steering-side.jpg)

The demonstrated steering travel was limited; actual wheel angles, loaded voltage regulation and wiring current ratings remain unverified. The pictured prototype is an experimental bench setup, not a finalized power harness. Combined manual command integration was subsequently demonstrated as described below.

## Hardware milestone — December 29, 2026: integrated manual control

The Arduino firmware was extended to combine I2C motor control and PWM steering in one program. The project author reported a successful hardware test after correcting the integrated sketch.

| Serial command | Requested action |
|---|---|
| `F` | Forward |
| `B` | Reverse |
| `S` | Stop |
| `L` | Steer left |
| `R` | Steer right |
| `C` | Center steering |

The controller uses reusable `setSpeed()` and `setSteering()` functions, constrains inputs, maps signed steering requests to nominal servo positions and accounts for the opposite motor orientations. Drive commands use M1 and M3 with opposite signs. This milestone is manual serial control, not autonomous driving or calibrated Ackermann motion.

**Troubleshooting:** A loss of power was investigated using a known-voltage multimeter check, unpowered continuity tests on the motor module and detached adapter harness, and battery voltage measurements. The pack initially measured approximately 0.02 V at its discharge output; subsequently, a reading of 12.55–12.56 V was reported. The underlying cause and individual cell condition remain unverified; the battery requires assessment before further use.

**Next:** read the motor driver's battery-voltage register, add low-voltage handling and a communication timeout, verify the permanent power harness, and calibrate steering. The exact final integrated sketch and separate per-command test results have not yet been added to this repository.

## Repository structure

```text
ackermann-lab-/
├── CMakeLists.txt
├── arduino/
│   ├── ackermann_controller/
│   │   └── ackermann_controller.ino
│   └── motor_control_test/
│       └── motor_control_test.ino
├── include/
│   └── vehicle_command.hpp
└── src/
    ├── main.cpp
    └── vehicle_command.cpp
```

### Key files

- [`include/vehicle_command.hpp`](https://github.com/Brighht/ackermann-lab-/blob/main/include/vehicle_command.hpp) — defines the command data passed through the control stack.
- [`src/vehicle_command.cpp`](https://github.com/Brighht/ackermann-lab-/blob/main/src/vehicle_command.cpp) — applies speed and steering limits and formats the command as text.
- [`src/main.cpp`](https://github.com/Brighht/ackermann-lab-/blob/main/src/main.cpp) — runs the validation → serialization example and checks the expected string.
- [`arduino/ackermann_controller/ackermann_controller.ino`](https://github.com/Brighht/ackermann-lab-/blob/main/arduino/ackermann_controller/ackermann_controller.ino) — reads serial characters at 9600 baud, buffers a line, splits its fields, and checks the message type, number text, and command ranges. The valid-command and error branches are placeholders.
- [`CMakeLists.txt`](https://github.com/Brighht/ackermann-lab-/blob/main/CMakeLists.txt) — builds the desktop project as C++17.

## Build and run

Requirements:

- C++17-compatible compiler
- CMake 3.16+

```bash
git clone https://github.com/Brighht/ackermann-lab-.git
cd ackermann-lab-

cmake -S . -B build
cmake --build build
./build/ackermann_lab
```

Expected output from the current example:

```text
Validated speed: -1
Validated steeringAngle: 25
CMD,-1,25

PASS
```

The extra blank line comes from printing a string that already ends with a newline using `std::endl`. `PASS` checks this one example, including the terminator; it is not a full test suite.

## Development roadmap

| Stage | Goal | Status |
|---|---|---|
| 1 | C++ project + CMake foundation | ✅ Complete |
| 2 | Vehicle command representation and validation | ✅ Complete for current limits |
| 3 | Format newline-terminated command and check example output | ✅ Complete locally |
| 4 | Arduino receive/parse sketch | 🟡 Draft; hardware verification pending |
| 5 | Establish Raspberry Pi ↔ Arduino serial link | ⏳ Next |
| 6 | Steering and motor hardware interfaces | 🟡 Manual drive and steering integration demonstrated; calibration, wiring validation and safety monitoring pending |
| 7 | Sensor acquisition and feedback | ⏳ Planned |
| 8 | Closed-loop vehicle experiments | ⏳ Planned |
| 9 | Higher-level navigation | ⏳ Planned |

The roadmap reflects intended work, not completed functionality. Completed features will be documented here as they are implemented and tested.

## Engineering decisions so far

**Why validate commands separately?**  
The requested motion and the motion the hardware is allowed to receive are different concepts. Keeping validation in its own function creates a clear safety boundary and makes the behavior easy to test.

**Why Raspberry Pi + Arduino?**  
The planned split gives the Raspberry Pi room for higher-level robotics software while the Arduino can focus on deterministic hardware-facing tasks such as actuator commands and sensor reads.

**Why CMake?**  
The project is expected to grow beyond a single source file. CMake provides a repeatable build structure as communication, hardware, and testing modules are added.

## Hardware

- Raspberry Pi 5
- Arduino Uno
- Ackermann-steering chassis
- Steering and drive hardware

Additional sensors and electronics will be documented when they are actually integrated.

## Current learning focus

This project is being developed incrementally to build practical understanding of:

- modern C++ project organization;
- interfaces between software modules;
- validation and safety boundaries;
- serial communication;
- embedded control;
- sensor integration;
- vehicle kinematics and autonomous navigation.

---

**Project repository:** [github.com/Brighht/ackermann-lab-](https://github.com/Brighht/ackermann-lab-)
