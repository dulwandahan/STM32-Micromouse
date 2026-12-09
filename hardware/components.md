# Components

| Component | Quantity | Role / verification |
|---|---:|---|
| STM32 Black Pill | 1 | Main controller; exact MCU unconfirmed |
| ESP32 DevKit | 1 | Earlier experimental controller |
| TCA9548A | 1 | I²C channel isolation |
| VL53L0X ToF | 4 | Reported hardware; three initialized in archive |
| MPU-series IMU | 1 | Gyro sensing; archive uses MPU6050-style registers; exact part unconfirmed |
| TB6612FNG-style dual H-bridge | 1 | DC motor control; verify chip marking |
| N20 geared DC encoder motors | 2 | Rear differential drive |
| Ball caster | 1 | Front support |
| Buck converters | 2 | Separate 5 V and 3.3 V rails |
| Battery | 1 | Approximately 7 V reported; 1000 mAh visible in photo |
| HC-05 | 1 | Serial diagnostics in archive; physical installation unconfirmed |
| Buttons / LEDs | 2 each | Start/stop and status in archive |
| Laser-cut plastic chassis | 1 | Final mechanical platform |
| Ribbon wires | As needed | Modular interconnections |

The initial perfboard chassis was unsuccessful. The final laser-cut design successfully solved a maze according to the developer. No competition ranking or measured speed is claimed.
