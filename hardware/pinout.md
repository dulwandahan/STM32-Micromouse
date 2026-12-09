# GPIO and bus mapping

Derived from the archived sketch; verify against the physical robot and selected MCU.

| Interface | STM32 pins | Function |
|---|---|---|
| I²C | PB7 / PB6 | SDA / SCL |
| Motor driver | PB0 | STBY |
| Motor driver | PA1 / PA2 / PA3 | AIN1 / AIN2 / PWMA (right) |
| Motor driver | PA7 / PB1 / PB10 | BIN1 / BIN2 / PWMB (left) |
| Left encoder | PA6 / PB5 | A / B — TIM3 |
| Right encoder | PA9 / PA8 | A / B — TIM1 |
| Bluetooth | PB4 / PB3 | MCU RX / TX (cross to module TX / RX) |
| Buttons | PB12 / PB13 | Start / stop, active low |
| LEDs | PB14 / PB15 | OK / fault |

## I²C devices
| Device | Address | Channel |
|---|---|---|
| TCA9548A | 0x70 | Upstream |
| Left ToF | 0x29 | 0 |
| Front ToF | 0x29 | 1 |
| Right ToF | 0x29 | 6 |
| MPU-series IMU | 0x68 | Upstream |
| Fourth ToF | Not established | Not configured in archive |

Bus clock: 100 kHz. Verify pull-up voltage and alternate-function mappings for the actual MCU. All modules require a common ground. Use current-limiting resistors for external LEDs.
