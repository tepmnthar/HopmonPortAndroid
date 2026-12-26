# Behavior references

Addresses refer to the supported English x86 Hopmon 2.0 executable, image base `00400000`. Two independent checks use different sources of evidence.

## Original executable

First import the game with the Windows build so build/HopmonData contains verified resources. Use Python with Unicorn 2.1.4 and your own unmodified English game archive. The harness verifies the executable's digest and runs bounded routines in emulated memory. It does not launch the game. In a Visual Studio x64 developer PowerShell with CMake and Ninja:

```powershell
$zip = "$env:USERPROFILE\Downloads\Hopmon_v2.0_Win_Preinstalled_EN.zip"
$data = (Resolve-Path build/HopmonData).Path
New-Item -ItemType Directory -Force build | Out-Null
python -B tests/original_player.py $zip build/reference.txt
python -B tests/original_fire.py $zip
python -B tests/original_camera.py $zip
cmake -S . -B build/logic -G Ninja -DHOPMON_GAME=OFF -DBUILD_TESTING=ON "-DHOPMON_REFERENCE=$PWD/build/reference.txt" "-DHOPMON_DATA=$data"
cmake --build build/logic
ctest --test-dir build/logic --output-on-failure
```

- **Player.** `original_player.py` runs StartMoving, StartArrow and ProcessFrame (`427BE0`, `427D10`, `428010`) with controlled map, inventory, sound, animation and math services. The `original_player` test compares 2,312 samples in 32 cases. It checks state, timer, reserved tile, facing, energy, animation frame, inventory, deposits, and position and height within 0.0001 world units. At tick zero a movement command has run but the first 10 ms clock step has yet to occur.
- **Player shots.** `original_fire.py` runs CheckCollisionWithEnemy (`426DC0`) with synthetic object lists. It supplies distance math, records hit effects and substitutes the transition to dying. The original code performs slot traversal, radius comparison, shield decrement and projectile consumption. The `simulation` test runs the same contact cases through the port, plus wall, height and slot reuse checks.
- **Camera.** `original_camera.py` checks horizontal turns, conflicting keys, held turns and pitch limits in the emulated original. The C++ input and simulation tests check the command tick, 60-step turn, movement after a turn and simultaneous pitch and yaw. These are targeted assertions, unlike the per-sample comparison for XPac.

## Verified correction

`426DDB` loops over three shot slots, then `426E1B` visits up to 30 enemy slots. A hit consumes the shot at `426EDC`. The jump at `426EE1` continues the same shot's inner loop. One shot can hit two overlapping targets, even if the first is invulnerable. The next shot skips dying targets. `426FF0` reuses the first free shot slot.

Only the breakable branch at `426E79` reaches `CreatePacFireHit` at `426ECB`, including nonfatal damage. This requests sound 234 at `418D18`. Hitting a wall at `4273D0` simply deactivates the shot. The prior port removed a shot on its first contact and inferred hits from any missing shot, including a projectile that crossed the boundary of the map.

## Port regression baseline

The `full_simulation` test uses the original imported maps, decoded weapon model bounds, a fixed seed and scripted input. It records selected fields every tick for 4,000 ticks in each of 45 isolated worlds, including ticks after death. A separate 6,505-tick stage one replay fires eight shots and delivers four crystals. Only stage one has a complete playthrough.

The [regression history](regression.csv) preserves each stage digest and the separate replay. These are port snapshots. They cover selected state fields, including rounded coordinates, enemy states, the random stream, counts of effects and sound IDs. See `Trace::record` in [simulation.cpp](../tests/simulation.cpp) for the exact fields.

1. **Structural changes.** The initial split matched the `baseline` port for all 186,505 sampled steps. The baseline used decoded CPU mesh bounds and captured sound IDs before playback.
2. **Projectile correction.** The full digest changed on 38 stage traces and the replay (`shot_fix`). Omitting sound 234 and 35-tick hit sparks produced identical results before and after the fix (`prior_control`). Synthetic positions exercise overlaps absent from those routes.
3. **Timing correction.** Applying only the original command timing to an independent copy of the earlier simulation gave `timing_reference`. Timing changed 41 of the 45 stage control traces, leaving the replay control unchanged. With the same two effects excluded, all 46 controls matched the corrected port (`timing_control`). The test checks both that control and the current full digest (`final`), including the effects.

## Command processing

The following corrections are implemented in the port. The batch tests exercise one- and multi-step inputs, including simultaneous direction and fire commands.

| Area | Evidence |
| --- | --- |
| Timing | `402682–4026B2`, `416EB8`, `420604–4206CA` process up to 20 ticks of 10 ms before one input poll. Enemies and map objects advance at `4206A8–4206B3` before the next player command. The initial port sampled each tick before those updates. Batching affects pursuit and movement at low frame rates. |
| Input | `40DDE0`, `4207FB–420870` combine independent press edges from both Shift keys, Z and joystick button 0. Combining held states first can lose the second edge. `420975–42099E` fires before moving at `420A96`. |
| Camera | `4209A3–420A13` evaluates vertical and horizontal controls independently. `4215D0` sets a zero turn timer. `42185E–421939` then advances rotation over 60 ticks. The initial port used a single direction and advanced rotation on the command tick. |

## Limits of comparison

| Area | Remaining differences |
| --- | --- |
| Random draws | `427174–4271C9`, `427418`, `4136CD` choose two random textures per rendered player shot through the shared CRT stream. The port animates shots by elapsed ticks. Matching a seeded simulation alone cannot prove identical enemy paths across different rendering schedules. |
| Audio and effects | `420D90–420E39` uses 3D distance, with a silent hidden player, full volume below 130 units, and silence above 550. The port uses a two-dimensional cutoff at 450. Hit triggers are checked separately from volume, particle appearance, and the original particle pool limit. |

The checks exercise selected routines and scripted paths. They do not establish frame-by-frame equivalence of the complete game.
