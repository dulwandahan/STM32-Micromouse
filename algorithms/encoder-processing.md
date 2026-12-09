# STM32 encoder processing

[Project home](../README.md) · [Motion control](motion-control.md)

Source: [`Micromouse.ino`](../firmware/Micromouse/Micromouse.ino), `configureEncoderPins`, `setupEncoderTimer`, `updateEncoderCounts`, `getDistanceMM`, `getAngleDeg`.

| Wheel | Timer | Pins |
|---|---|---|
| Left | TIM3 | PA6, PB5 (AF2) |
| Right | TIM1 | PA9, PA8 (AF1) |

Both timers use TI12 quadrature mode, period 65535, prescaler zero and input filter 3. The firmware subtracts signed 16-bit differences from accumulated counts, reflecting its configured direction convention. Modular differences handle counter wrap provided fewer than 32768 counts occur between samples. Confirm alternate functions against the actual STM32 variant.

## Odometry

Nominal wheel diameter D = 34 mm, wheelbase B = 103 mm, effective counts per revolution C = 715.

- Distance per tick = πD/C ≈ 0.1494 mm.
- Travel = (leftCount + rightCount)/2 × mmPerTick.
- Heading estimate = (rightCount − leftCount) × degPerTick.
- Nominal degPerTick = (mmPerTick/B) × 180/π ≈ 0.0831°.

The code uses integer averaging for travel. These are nominal calculations, not measured accuracy. Wheel slip, effective diameter, encoder polarity and wheelbase require calibration. Changing `MMPT` does not automatically recompute `degPerTick` in the archived code.

## Calibration procedure (proposed)

With wheels raised, verify count direction and motor mapping. On a flat surface, measure actual straight travel over repeated runs and estimate effective mm/tick. Measure 90° turns in both directions; adjust turn targets separately if needed. Record repeatability and battery conditions. Keep a physical power disconnect available because blocking motion loops do not continuously poll stop commands.
