<p align="center"><img src="assets/banner.svg" alt="MICROMOUSE — Autonomous Maze-Solving Robot" width="100%"></p>

<h1 align="center">STM32 Micromouse</h1>
<p align="center"><b>Autonomous navigation · Embedded control · Mechanical prototyping</b></p>
<p align="center">
  <img src="https://img.shields.io/badge/MCU-STM32-24465A?style=flat-square" alt="STM32">
  <img src="https://img.shields.io/badge/Firmware-C%2B%2B-24465A?style=flat-square" alt="C++">
  <img src="https://img.shields.io/badge/Navigation-Flood%20Fill-24465A?style=flat-square" alt="Flood Fill">
  <img src="https://img.shields.io/badge/Control-PID-24465A?style=flat-square" alt="PID">
  <img src="https://img.shields.io/badge/Status-Functional%20prototype-287D78?style=flat-square" alt="Functional prototype">
</p>
<p align="center"><a href="#overview">Overview</a> · <a href="#hardware">Hardware</a> · <a href="#navigation-and-control">Navigation</a> · <a href="#prototype-evolution">Development</a> · <a href="#documentation">Documentation</a></p>

## Overview

MICROMOUSE is an autonomous mobile robot designed to explore an unknown maze, detect walls, build a cell-based map and navigate toward the maze center. The intended mission also includes returning to the starting cell. The project combines STM32 peripheral programming, optical distance sensing, differential-drive control and iterative mechanical design.

The final laser-cut prototype successfully solved a complete maze and participated in a robotics competition. It did not win; the finals exposed opportunities to improve integration and traversal performance against PCB-based competitors.

| 16 × 16 | 180 mm | 2 encoder motors | 4 ToF sensors |
|:---:|:---:|:---:|:---:|
| Archived maze grid | Configured cell pitch | Differential drive | Reported final hardware |

> **Archive note:** The original firmware is preserved for engineering reference. Its exact relationship to the successful competition revision is unverified. The archive initializes three ToF channels, while the final hardware is reported to have four.

## Final prototype

<p align="center">
  <img src="assets/photos/development/final-prototype-01.webp" width="46%" alt="Final Micromouse prototype — view 1">
  <img src="assets/photos/development/final-prototype-02.webp" width="46%" alt="Final Micromouse prototype — view 2">
</p>
<p align="center">
  <img src="assets/photos/development/final-prototype-03.webp" width="46%" alt="Final Micromouse prototype — view 3">
  <img src="assets/photos/development/final-prototype-04.webp" width="46%" alt="Final Micromouse prototype — view 4">
</p>

The final assembly uses a two-level plastic chassis, brass spacers, an upper battery platform and modular electronics on the lower deck. These are original photographs of the assembled robot.

## Hardware

<p align="center"><img src="hardware/system-architecture.svg" alt="Micromouse system architecture" width="100%"></p>

| Component | Engineering role |
|---|---|
| STM32 Black Pill | Navigation, peripheral interfaces and motion control |
| TCA9548A multiplexer | Isolates sensors with identical I²C addresses |
| VL53L0X ToF modules | Front and side wall detection |
| MPU-series IMU | Angular sensing and calibration experiments |
| Dual H-bridge (TB6612FNG-style) | PWM and direction control of DC motors |
| Two N20 encoder motors | Rear differential drive and feedback |
| Front ball caster | Passive mechanical support |
| Two buck converters | Separate 5 V and 3.3 V regulated rails |
| Laser-cut plastic chassis | Dedicated mechanical mounting platform |

<details>
<summary><b>Wiring and sensor geometry</b></summary>

<img src="hardware/wiring-diagram.svg" alt="Archived GPIO wiring" width="100%">
<img src="hardware/sensor-layout.svg" alt="Conceptual four-sensor arrangement" width="100%">

The diagrams are functional references, not manufacturing schematics. Exact MCU, IMU and driver variants, sensor angles and power rail assignments require physical verification.

</details>

## Navigation and control

```mermaid
flowchart TD
    A[Read ToF sensors] --> B[Update wall map]
    B --> C[Compute flood-fill distances]
    C --> D[Select accessible neighbor]
    D --> E[Turn and move one cell]
    E --> F[Update estimated pose]
    F --> G{Goal reached?}
    G -- No --> A
    G -- Yes --> H[Stop]
```

**Mission scope:** The developer describes a center-and-return mission. The archived sketch declares `ST_RETURN`, but its exploration routine calls `stopAll()` at the center; no automatic return transition is implemented in this archive. A working return-capable revision has not been verified. The diagram above describes the archived behavior.

**Perception:** Multiplexed I²C channels allow sensors sharing address `0x29` to be accessed independently. The multiplexer improves address management, not intrinsic optical accuracy.

**Planning:** Breadth-first flood fill computes minimum cell distances from the four central goal cells. Wall bitmasks represent north, east, south and west boundaries. The planner recomputes as new walls are discovered.

**Control:** Encoder-derived heading error feeds a PID correction to the left and right PWM commands. Independent encoder targets govern turns. TIM3 and TIM1 handle quadrature decoding for the left and right wheels respectively. The archived gyro is initialized and calibrated but does not close the turning loop.

| Archived parameter | Value |
|---|---:|
| Wheel diameter | 34 mm |
| Wheelbase | 103 mm |
| Nominal counts per revolution | 715 |
| Nominal travel per count | 0.1494 mm |
| PID gains (P / I / D) | 0.9 / 0.02 / 0.001 |
| Front wall / side opening thresholds | 120 / 150 mm |

These are configured or calculated values, not measured accuracy or competition benchmarks.

## Prototype evolution

<table>
<tr><td width="50%" align="center"><img src="assets/photos/development/01-breadboard-testing.webp" width="100%" alt="Breadboard experiments"><br><b>01 — Breadboard testing</b></td><td width="50%" align="center"><img src="assets/photos/development/02-component-layout.webp" width="100%" alt="Component layout"><br><b>02 — Component placement</b></td></tr>
<tr><td colspan="2">Initial ESP32 experiments exposed I²C communication difficulties. A multiplexer was introduced, and development returned to STM32.</td></tr>
<tr><td colspan="2" align="center"><img src="assets/photos/development/03-perfboard-prototype.webp" width="48%" alt="Perfboard prototype"><br><b>03 — Soldered perfboard prototype</b><br>The combined electrical and structural platform did not operate as intended.</td></tr>
<tr><td align="center"><img src="assets/photos/development/04-chassis-layout.webp" width="100%" alt="Chassis layout"><br><b>04 — Mechanical layout</b></td><td align="center"><img src="assets/photos/development/05-laser-cut-chassis.webp" width="100%" alt="Laser-cut chassis"><br><b>05 — Laser-cut platform</b></td></tr>
<tr><td colspan="2">A dedicated plastic chassis and modular ribbon-wire connections separated mechanical support from electrical interconnections, improving practical reliability.</td></tr>
</table>

Original development photographs; not a verified photograph of the complete competition assembly. See [design evolution](mechanical/design-evolution.md).

## Engineering outcomes

| Challenge | Design response |
|---|---|
| Shared sensor address | I²C channel isolation |
| Controller selection | ESP32 experimentation and STM32 integration |
| Unsuccessful perfboard assembly | Laser-cut chassis and modular wiring |
| Unequal wheel movement | Encoder-based PID heading correction |
| Unknown maze topology | Dynamic flood-fill planning |
| Competition constraints | Roadmap for PCB integration and faster traversal |

The successful maze completion is developer-reported. No competition ranking, traversal time or comparative accuracy measurements are available. The PCB-based competitors motivated further improvements; PCB construction alone is not established as the cause of the competition result.

## Getting started

1. Review the [hardware pinout](hardware/pinout.md) and [power supply guide](hardware/power-supply.md).
2. Install Arduino IDE, STM32duino board support and Adafruit VL53L0X with its dependencies.
3. Open [`Micromouse.ino`](firmware/Micromouse/Micromouse.ino) and select the verified Black Pill MCU variant.
4. Follow the [installation guide](docs/installation.md) and [calibration procedure](docs/calibration.md) before applying motor power.

**Safety and archive limitations:** Compilation is unverified; the declaration order of `targetDistanceMM` may need correction. Blocking motion routines do not continuously service stop commands, and timeouts may cause incorrect pose updates. Use a physical motor power disconnect and supervised testing. Do not run the archived firmware unattended.

## Documentation

| Area | Resources |
|---|---|
| Firmware | [Archive notes](firmware/README.md) · [Source](firmware/Micromouse/Micromouse.ino) |
| Hardware | [Pinout](hardware/pinout.md) · [Components](hardware/components.md) · [Power](hardware/power-supply.md) |
| Mechanical | [Design evolution](mechanical/design-evolution.md) |
| Algorithms | [Flood fill](algorithms/flood-fill.md) · [Motion control](algorithms/motion-control.md) · [Encoders](algorithms/encoder-processing.md) · [Wall detection](algorithms/wall-detection.md) |
| Commissioning | [Installation](docs/installation.md) · [Calibration](docs/calibration.md) · [Troubleshooting](docs/troubleshooting.md) |
| Engineering | [Challenges](docs/engineering-challenges.md) · [Roadmap](docs/future-improvements.md) |

## Repository structure

```text
STM32-Micromouse/
├── firmware/       # Original STM32 sketch and build notes
├── hardware/       # Diagrams, pinout, components and power
├── mechanical/     # Prototype development history
├── algorithms/     # Planning, sensing and control
├── docs/           # Installation, calibration and roadmap
├── assets/         # Animated banner and prototype photos
└── README.md
```

## Future development

- Reliable motion failure handling, non-blocking control and invalid range rejection.
- Fourth sensor integration and calibrated encoder/gyro fusion.
- Custom PCB, compact mechanical packaging and improved cable retention.
- Acceleration profiles, return-to-start and validated high-speed traversal.

These are proposed improvements, not completed capabilities.

---
<p align="center"><b>MICROMOUSE</b> · Perception / Planning / Control</p>
