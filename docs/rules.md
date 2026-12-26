# Hopmon 2.0 player rules

These references are virtual addresses in the supplied Hopmon.exe at image base 0x400000. The matching Hopmon.pdb provides symbols. The port reconstructs behavior from instructions and symbols. The original C++ source was unavailable.

| Addresses | Observed behavior |
| --- | --- |
| 402682, 402699, 416EB8, 420604 | Each simulation tick lasts 10 ms. The original processes up to 20 ticks before reading input. |
| 4233BE, 4235F0, 4236A0, 424156 | Tiles span 40 units. Voids, walls, uppercase objects and both gate types block the player. Shots can cross voids. The eight cells around a volcano count as solid. |
| 427700, 427A00, 427B50 | Models 148, 149, 150 and 199. The player faces up at spawn. Directions 0 through 3 mean up, right, down and left. |
| 427BE0, 428089 | A hop takes 40 ticks plus three per carried crystal. Horizontal speed is constant and the sine arc peaks at 15 units. New pickups affect the next hop. Takeoff, flight and landing use frames 1, 0 and 2. |
| 427D10, 4282B6, 423930 | The symbols `[`, `>`, `]` and `<` push up, right, down and left. A slide lasts 20 ticks on frame 3. The player can turn independently. |
| 417B10, 40F8E0, 4137E0 | Pickups are checked only while hopping or sliding. Sphere radii are 13 for the player, 8 for a crystal and 8 for a player shot. |
| 4184EC, 417C10, 428549 | Crystals stack 20 units above the player center at 12-unit intervals. Standing still on the star transfers the top crystal every 80 ticks. Clearing the stage takes another 80 ticks. |
| 40DDE0, 420975, 42802B, 427B30 | A new shot requires a press edge and 1000 energy. Firing drains energy. It regenerates by three per tick. Initial energy is zero. The original Reset leaves it untouched. |
| 426C10, 426DC0, 426FF0, 427300 | Up to three shots start 20 units ahead and move 2.5 units per tick. Invulnerable enemies also absorb shots. |
| 427E00, 42843C, 4182D0, 418569 | The death arc peaks at 140 over a 200-tick half sine. Dropped crystals scatter in random directions, rising in a 60-unit arc over 160 ticks before falling 1.4 units per tick. |

## Reproduction

Configure the [integration tests](parity.md) with a verified HopmonData folder. The rules and replay targets use the same CMake library as the port.

```powershell
ctest --test-dir build/logic --output-on-failure -R '^(rules|replay)$'
```

The rule checks cover spawn points, the 534 crystals and small test maps for jumps, gates, arrows, deliveries, deaths and firing boundaries. The replay uses the production World step and a per-session Windows CRT-compatible random stream seeded with 1. Each line of [level01.txt](../tests/fixtures/level01.txt) gives the duration and action. U, R, D and L are directions. F fires. A period releases all controls.

The expected stage-one route fires eight shots, delivers four crystals and clears the stage in 6,505 ticks. The optional `--record` flag before the game data path searches gate timings and rewrites the checked-in tape. Verify intentional behavioral changes against original traces before replacing any reference data.

See [the original x86 comparisons and regression coverage](parity.md) for the difference between direct executable checks and port snapshots.
