# Hopmon 2.0 maps and enemies

Run `python -B tools/make_index.py <original.zip>` from the project root to check the map order against the original executable in memory. GetMapResId at 00420EE0 defines the order. Stage 1 uses resource 284, stages 2 through 8 use 277 through 283, stage 9 uses 276, stages 10 through 15 use 265 through 270, and the last 30 use 285 through 314.

The tests read the imported .map files with the production map decoder. The trailing underscore separator is removed. The original pads each side with void cells. The port checks boundaries relative to the unpadded top-left corner.

## References

The following x86 virtual addresses use function names from the matching PDB.

| Address | Function | Behavior |
| --- | --- | --- |
| 00423B50 | XMap::_LoadMapArray | Skip separators and create terrain, ground occupancy and UFO occupancy layers. |
| 00423E50 | XMap::_CreateMapObject | Tiles span 40 units. @ marks spawn, $ a crystal, * a teleporter and . a void. Numbers 1 to 3 set wall height. |
| 004235F0 | XMap::IsBlocked_Pac | Voids, uppercase objects, walls and x/y gates block the player. |
| 004236A0 | XMap::IsBlocked_Fire | Uppercase objects and walls block player shots. |
| 00423710 | XMap::IsBlocked_Enemy | Ground enemies also avoid + and reserved ground cells. |
| 004237C0 | XMap::IsBlocked_UFO | UFOs avoid voids, P, 3 and occupied UFO cells. |
| 00423930 | XMap::GetArrowDirection | `[`, `>`, `]` and `<` mean up, right, down and left. |
| 00424B20 | XMap::_CreateFloor | Texture atlases 156, 251 and 252 cover 15 stages each. |
| 00424F10 | XMap::_CreateWalls | Compare adjacent wall heights by layer and omit hidden faces. |
| 004256C0 | XMapObjectList::CreateMapObject | A marks a vertical cannon, N/S/E/W directional cannons, V a volcano, ! steam and P a barrier. |
| 0041B710 | XEnemyList::CreateEnemy | The 13 enemy and mechanism markers are a to e, m to r, x and y. |
| 0041C330 | XEnemyBase::StartMoving | Reserve the destination immediately and interpolate movement each frame. |
| 0041C9F0 | XEnemyBase::DefaultProcessWait | Weight forward by two and each side by one. Add one in the pursuit direction. Turn around only when necessary. |
| 0041C710 | XEnemyBase::SubProcessDying | Death adds 120 sin(pi t / 160) to Y. Remove the enemy below its radius. |
| 00426DC0 | XPacFireList::CheckCollisionWithEnemy | Sphere collisions consume a shot even if the target is invulnerable. |

## Coverage

Follow the [integration test setup](parity.md) and run the enemies test with CTest. The test checks exclusive occupancy and bounds for 4,000 simulation ticks per stage. It also checks hit responses for the 13 enemy and mechanism types.

Rotation accumulates at fixed intervals in the port. Some original rotations used render timing. Random decisions use a session-owned implementation of the Windows CRT sequence modulo a range. Seeds and the order of random calls affect the path. The test does not compare frames with the original executable.
