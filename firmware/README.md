# Archived Micromouse firmware

`Micromouse/Micromouse.ino` is the original supplied sketch, preserved byte-for-byte. The developer reports successful maze solving with the final robot; the exact firmware revision used for that run is not established.

## Build environment
Use Arduino IDE with STM32duino board support, select the exact Black Pill MCU variant after inspecting its marking, and install Adafruit VL53L0X and its dependencies. The sketch uses Arduino, Wire, SoftwareSerial and STM32 HardwareTimer/HAL. USB serial is configured at 115200 baud and HC-05 serial at 9600 baud. Compilation and hardware operation have not been verified for this archive.

## Known review items
- `targetDistanceMM` is referenced before its declaration; move its declaration before the first use if compilation fails. Preserve this archive separately.
- Three ToF channels are initialized, not four.
- Gyro calibration and integration exist, but turning uses encoder targets; gyro feedback is not used in the blocking turn loop.
- Turn and forward timeouts do not propagate a distinct failure status to the maze pose update. Stop commands are not serviced continuously inside blocking motion loops. Test with wheels lifted and a physical power disconnect available.
- Speed-run code exists, but the supplied command flow does not enter that state. Return-to-start is not implemented.
- Invalid ranging status is mapped to maximum range, which can be mistaken for open space.

See [hardware pinout](../hardware/pinout.md) before wiring. Do not assume the archived sketch is ready for unattended operation.
