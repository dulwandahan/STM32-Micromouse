# Installation and commissioning

[Project home](../README.md) · [Archived firmware](../firmware/Micromouse/Micromouse.ino)

## Requirements
- STM32 Black Pill (verify the exact MCU marking), Arduino IDE with STM32duino core, Adafruit VL53L0X and its dependencies.
- Arduino Wire, SoftwareSerial and STM32 HardwareTimer/HAL supplied by the selected core.
- TCA9548A, ToF modules, MPU-series IMU, dual DC motor driver, N20 encoder motors and regulated power rails.

## Build and deploy
1. Open `firmware/Micromouse/Micromouse.ino` in Arduino IDE. Select the exact MCU and supported upload method (USB DFU or SWD as appropriate to the board).
2. Install the libraries and verify compilation before connecting motor power. The archive references `targetDistanceMM` before its declaration; if compilation fails there, move the declaration above its first use in a separate working copy.
3. Follow the [pinout](../hardware/pinout.md) and [power guide](../hardware/power-supply.md). Verify logic voltage, pull-ups, common ground and motor ratings. Do not backfeed USB or join the two regulator outputs.
4. With wheels lifted and motor power disconnected initially, upload and open USB serial at 115200 baud. HC-05 serial is configured at 9600 baud. Use newline-terminated commands.
5. Check `MUX NOT FOUND`, `ToF ready`, and `MPU NOT found` diagnostics. The archive initializes channels 0, 1 and 6; the reported final hardware has four sensors, so do not assume the fourth is supported.
6. Verify encoder directions and motor polarity with a physical power disconnect available. Follow [calibration](calibration.md) before attempting exploration.

## Commands
| Command | Purpose |
|---|---|
| H / ? | Help / configuration (USB output) |
| P / D | Maze and distance map / pose |
| R / C | Reset encoders / reset maze |
| Q / E / Z | Left / right / 180° turn |
| F / B | Raw forward / backward; may continue until stopped |
| M / S | Explore / stop |
| VNAME=value | Change runtime parameter |

Stop commands are not serviced continuously during blocking motion. Use a physical disconnect; do not rely on software stop alone. The archived sketch has not been compiled or tested here. The final successful competition revision is not established.
