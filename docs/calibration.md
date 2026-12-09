# Calibration and validation

[Project home](../README.md) · [Archived firmware](../firmware/Micromouse/Micromouse.ino)

Perform tests on a clear bench or controlled maze, with a physical motor power disconnect. Record firmware revision, battery voltage, surface, measured results and parameter changes. Values below are archived defaults, not measured accuracy.

| Parameter | Default | Purpose |
|---|---:|---|
| DP | 50 | Drive PWM |
| TP | 50 | Turn PWM |
| T90 | 500 | 90° encoder target |
| T180 | 1000 | 180° encoder target |
| MMPT | ~0.1494 | mm per encoder count |
| FW | 120 | Front wall threshold (mm) |
| SO | 150 | Side opening threshold (mm) |
| TOL | 1 | Configured distance tolerance (mm) |

## Procedure
1. Verify both encoders count consistently in the expected direction. Reset with `R`. Rotate each wheel through a measured revolution and compare with nominal 715 counts.
2. Measure travel over a known straight distance. Compute effective mm/count = measured distance / mean absolute wheel counts. Compare with π × 34 / 715. Apply `VMMPT=value` only after validating counts and polarity.
3. Test `Q`, `E`, `Z` at low speed in a clear area. Measure actual heading externally; tune `VT90=value` and `VT180=value` in small increments. The gyro is calibrated at startup but does not close the archived turning loop.
4. Keep the robot stationary during gyro bias calibration (400 samples). Check drift separately from encoder errors.
5. Test each ToF channel against known wall distances and openings. Verify mounting angles physically; the reported side angle and archive's LEFT45/RIGHT45 naming differ. Invalid ranges must not be treated as reliable openings.
6. Test straight motion, then one-cell and multi-cell exploration in a known maze. The archived cell pitch is 180 mm; verify actual pitch. Compare physical pose with `D` and wall map with `P` after each test.

The straight PID gains are 0.9 / 0.02 / 0.001; these are code constants/defaults rather than serial tuning commands. Runtime V commands are not a persistent calibration store. Record validated settings separately. See [motion control](../algorithms/motion-control.md).

## Suggested test record
| Test | Expected | Measured | Pass/fail |
|---|---|---|---|
| Wheel revolution | Consistent counts | — | — |
| Straight travel | Repeatable distance | — | — |
| Left/right turn | 90° | — | — |
| Wall detection | Correct wall classification | — | — |
| Complete maze | Goal reached | — | — |
