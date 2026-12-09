# Mechanical design evolution

[Project home](../README.md) · [Hardware](../hardware/components.md)

The project progressed from breadboard experiments to a soldered perfboard chassis and finally a dedicated laser-cut plastic chassis. The developer reports that the final robot solved a complete maze and participated in a competition without winning. No timed run or ranking is available.

## 01 — Breadboard experimentation

<img src="../assets/photos/development/01-breadboard-testing.webp" width="480" alt="ESP32 breadboard experiments">

Early ESP32 testing included four ToF modules, an IMU and a motor driver. Multiple sensors on the I²C bus caused communication difficulties. A multiplexer was introduced to isolate same-address devices; this improves address management, not intrinsic optical accuracy. The controller was eventually changed back to STM32.

## 02 — Component placement

<img src="../assets/photos/development/02-component-layout.webp" width="480" alt="Component placement on perfboard">

The layout trial positioned the Black Pill, multiplexer, motor driver and IMU on perfboard alongside a 1000 mAh battery pack. The design aimed to consolidate electronics and structural support.

## 03 — Soldered prototype

<img src="../assets/photos/development/03-perfboard-prototype.webp" width="480" alt="Assembled perfboard prototype">

The perfboard served as the main chassis. This prototype did not operate as intended. The developer attributed the difficulty to the integrated construction; the exact electrical or mechanical failure mechanism was not isolated. A dedicated mechanical platform was selected for the next iteration.

## 04 — Chassis layout

<img src="../assets/photos/development/04-chassis-layout.webp" width="480" alt="Marked chassis layout">

The layout includes component mounting holes, cutouts and alignment markings. The photograph documents the fabrication process, not a dimensioned CAD drawing.

## 05 — Laser-cut platform

<img src="../assets/photos/development/05-laser-cut-chassis.webp" width="480" alt="Laser-cut plastic chassis with modules">

The redesigned platform separates mechanical support from electrical connections. Ribbon-wire interconnections made the assembly more reliable in the developer's experience, despite a less tidy appearance. The rear differential drive uses two N20 encoder motors and a front ball caster. Separate buck converters provide 5 V and 3.3 V rails from the battery.

## Outcome and lessons

The final design eventually solved the maze. The competition included PCB-based competitors; the robot did not win. No evidence isolates PCB construction as the sole cause of the result. A custom PCB, improved cable retention, calibrated sensor mounts and repeatable motion tests are proposed next steps.

The photographs show development stages, not a verified final competition assembly. Original CAD dimensions, final wiring and performance measurements are unavailable. The archived firmware revision is not confirmed to be the competition revision.
