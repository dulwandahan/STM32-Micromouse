# Future improvements

[Project home](../README.md) · [Archived firmware](../firmware/Micromouse/Micromouse.ino)

The following are proposals, not implemented or measured achievements.

| Priority | Improvement | Validation criterion |
|---|---|---|
| P0 | Explicit motion success/failure and pose updates only on success | Inject timeout; pose remains consistent |
| P0 | Non-blocking motion and continuously serviced stop input | Measure worst-case stop latency |
| P0 | Distinguish invalid ToF readings from open space | Invalid samples never create false openings |
| P1 | Integrate fourth ToF channel and document geometry | All four channels independently verified |
| P1 | Encoder/gyro fusion and wall correction | Compare repeatability against baseline |
| P1 | Custom PCB with verified power and signal routing | Electrical checks, rail sag and thermal tests |
| P2 | Acceleration profiles and optimized traversal | Compare maze completion time under identical conditions |
| P2 | Return-to-start and reachable speed-run state | Demonstrate complete exploration and repeat run |
| P2 | Automated maze and planner tests | Validate wall symmetry, unreachable goals and path selection |

A compact PCB and improved mechanical packaging are motivated by the competition experience, but their benefits must be measured rather than assumed. Preserve the original competition-era archive and develop changes on a separate branch.
