# Play! Android virtual pad

Upstream source is [Play! at fcca0c4](https://github.com/jpd002/Play-/tree/fcca0c4ad8dc6cbc4f182194a067247a9c564f7c/Source/ui_android/java/com/virtualapplications/play). See the [original license](../third_party/licenses/raw/play_license.txt), also available offline in Credits.

The Java classes VirtualPadView, VirtualPadItem and VirtualPadButton are adapted from the upstream Android implementation. They retain its item list, pointer-ID dispatch, rectangular hit testing and per-button bitmap drawing. The Android View sits above the existing SDL surface. The game supplies the layout directly in place of the PS2 XML and InputManager calls. Controls ignore duplicate grabs and release on cancellation or a scene change.

PadCross supplies a fixed four-way control with a center dead zone and diagonal hysteresis. PadArt draws new icons for fire, camera and pause. PadInput sends held states and pending presses to the SDL simulation. The port does not include the emulator, its stick, or PS2 button artwork.

PadLayout, PadEditorActivity and PadEditorView implement position editing and persistence for this port. In menus the action buttons switch to confirm and back.

Run python -B tools/test_touch.py from the project root for the host-side input test. Device rendering, Android window lifecycle and physical controller interaction require a device.
