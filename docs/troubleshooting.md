# Troubleshooting

[Project home](../README.md) · [Archived firmware](../firmware/Micromouse/Micromouse.ino)

Disconnect motor power before changing wiring. Keep a physical disconnect available during all powered motion tests.

| Symptom | Checks / corrective action |
|---|---|
| Build fails | Verify exact MCU/core and library versions; check declaration order of `targetDistanceMM` in a working copy |
| MUX NOT FOUND | Check PB7 SDA, PB6 SCL, ground, compatible pull-ups and address 0x70 |
| ToF not ready | Check channel selection, sensor power and address 0x29; archive uses channels 0, 1, 6 |
| False open wall | Check sensor alignment, invalid range status, reflections and thresholds; archive maps invalid readings to maximum range |
| MPU NOT found | Verify upstream bus, address 0x68 and actual IMU model |
| Robot veers | Check encoder polarity, motor direction, wheel slip, PID correction sign and mechanical alignment |
| TURN TIMEOUT | Check binding, motor supply, encoder counts and turn targets; do not trust pose after timeout |
| Maze map inconsistent | Compare P and D output with physical walls and pose; reset map only after repositioning |
| Reset during motor startup | Check rail sag, converter current rating, wiring, decoupling and grounding |
| Stop command delayed | Blocking loops do not continuously poll commands; physically disconnect motor power |

## Diagnostic workflow
Start with power and continuity, then bus detection, individual sensors, encoders, motor direction and finally navigation. Change one parameter at a time. Keep serial logs with the firmware revision and test conditions. Do not run unattended until timeout handling and stop behavior have been validated.
