# Differential-drive motion control

[Project home](../README.md) · [Encoder processing](encoder-processing.md)

Source: [`Micromouse.ino`](../firmware/Micromouse/Micromouse.ino), `straightStep`, `turnToTargets`, `moveOneCellScanning`.

The two N20 geared DC motors are driven through PWM and direction signals. Channel B controls the left motor and channel A the right in the archived code.

## Straight-line PID

The feedback error is encoder-derived heading, not gyro angle or wheel speed. The controller computes `corr = Kp*err + Ki*integral + Kd*derivative`, then commands left PWM = base − corr and right PWM = base + corr. Verify correction polarity physically; it depends on encoder and motor conventions.

| Parameter | Archived default |
|---|---:|
| Kp / Ki / Kd | 0.9 / 0.02 / 0.001 |
| Drive PWM / minimum | 50 / 40 |
| Initial deadband distance | 30 mm |
| Angular deadband | 0.5° |
| Error clamp | ±5° |
| Correction clamp | ±15 PWM units, also limited to 20% of base |
| Slowdown zone | 60 mm |
| Distance tolerance | 1 mm (configured, not measured) |

Integral accumulation is bounded; integral and previous error reset when error is zero. Correction is quantized to integer PWM. The target distance is `CELL_MM / clamp(1.23 - 0.00115*CELL_MM, 0.3, 1.5)`, approximately 176.0 mm in encoder units for a 180 mm cell.

## Turning

90° turns use opposing ±500 tick targets; 180° uses ±1000. Each wheel is controlled independently with proportional magnitude (gain 0.5), bounded PWM 40–50 and a 150-tick slowdown zone. Completed wheels receive zero PWM. The turn timeout is 6 seconds; forward motion timeout is 8 seconds. The target values are empirical settings, not proof of angular accuracy.

## IMU

The archived MPU6050 code uses address 0x68, ±500°/s range, 65.5 LSB/(°/s), 400 bias samples and time integration of Z rate. It does not feed gyro angle into `straightStep` or `turnToTargets`. The developer reports using inertial sensing to assess turning; the final implementation is unverified.

## Reliability improvements (proposed)

Return explicit success/failure from motion routines; update pose only on success. Poll stop inputs inside motion loops or use a non-blocking state machine. Validate correction polarity, tune acceleration and deceleration, and fuse gyro and encoder feedback. The archived source also references `targetDistanceMM` before its declaration; verify compilation before deployment.
