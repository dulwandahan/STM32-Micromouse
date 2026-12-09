# Engineering challenges and competition experience

[Project home](../README.md) · [Archived firmware](../firmware/Micromouse/Micromouse.ino)

| Challenge | Response | Evidence / limitation |
|---|---|---|
| Shared ToF I²C address | Introduced TCA9548A channel isolation | Breadboard development and archived mux code; not a direct optical accuracy improvement |
| Controller selection | Experimented with ESP32, returned to STM32 | Developer account and prototype photographs |
| Integrated perfboard chassis failed | Separated mechanical structure from electrical wiring | Original perfboard and laser-cut chassis photographs; exact failure mechanism not isolated |
| Unequal wheel travel | Encoder-derived heading PID | Archived firmware; no measured tracking error available |
| Turning repeatability | Independent encoder targets and IMU experimentation | Archived gyro is not used as closed-loop turn feedback |
| Power requirements | Separate 5 V and 3.3 V buck converters | Reported design; rail assignments and current budget unverified |

## Outcome
The developer reports that the final laser-cut prototype successfully solved a complete maze and participated in a robotics competition. It did not win; competing PCB-based designs were challenging to match in the finals. No ranking, traversal time or comparative performance measurements are available. A PCB alone cannot be identified as the cause of the result.

The archived firmware is not confirmed as the exact successful-run revision. Its three initialized ToF channels differ from the reported four-sensor final design. Preserve this distinction in public claims.

See [mechanical development](../mechanical/design-evolution.md) and [flood fill](../algorithms/flood-fill.md) for the design history and algorithm.
