# ToF wall detection

[Project home](../README.md) · [Flood fill](flood-fill.md)

Source: [`Micromouse.ino`](../firmware/Micromouse/Micromouse.ino), `initTof`, `readTof`, `moveOneCellScanning`, `applyScanToWalls`.

The developer reports four physical ToF sensors: two forward-facing and two angled side sensors for early detection of openings. Exact mounting angles are unverified. The archived code initializes only three VL53L0X devices; names `LEFT45` and `RIGHT45` do not establish actual angles.

| Sensor | Multiplexer channel |
|---|---:|
| Left | 0 |
| Front | 1 |
| Right | 6 |

TCA9548A address 0x70; each sensor uses 0x29. I²C runs at 100 kHz on PB7 SDA and PB6 SCL. One channel is selected per measurement and all channels are disabled afterward. Timing budget is 33 ms per sensor; three sequential reads can consume roughly 99 ms or more, so five loop iterations are not a fixed sampling period.

## Decision logic

- Uninitialized sensor returns −1. Nonzero ranging status returns 1200 mm; valid values are clamped to 30–1200 mm.
- Every fifth motion-loop iteration, read left, front and right. A nonnegative front reading below 120 mm aborts motion.
- A side reading above 150 mm adds the difference between current and previous loop travel to its opening accumulator. At 50 mm the opening is latched; a nonqualifying reading resets the accumulator but not the latch.
- `applyScanToWalls` maps front and side observations relative to heading. Missing side opening latches become walls; front wall is added if motion aborts. The map update occurs before advancing the cell coordinates.

## Limitations and proposed validation

Invalid range status is treated as far distance, potentially misclassifying openings. An uninitialized front sensor does not trigger an abort. The opening accumulator measures only the most recent loop increment at each scan, not the full distance between sensor scans. The wall-to-cell association and thresholds require physical validation, particularly with angled sensors. The `blockMM` setting is declared but not used in this decision logic.

Test each channel separately, measure wall distances at known positions, verify sensor angles and map openings against the physical maze. Add explicit validity states, conservative stop behavior on front sensor failure, and a second front channel only after confirming final wiring. No four-sensor fusion or measured accuracy improvement is claimed for the archived sketch.
