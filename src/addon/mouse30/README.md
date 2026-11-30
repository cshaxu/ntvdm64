# Windows 3.0 protected-mode mouse container

MOUSE30.DRV reuses mouse31.asm without a second input or callback implementation.
Only the NE header position (0x400) and expected Windows version (3.0) differ.
The Win30 standard-mode loader rejected the 0x40-header container even after
lowering its version; the 0x400 container reached Program Manager and passed
actual pointer movement and File-menu button delivery in the private desktop.
Original Win30 MOUSE.DRV has the same header position and expected version.

Build through tools/build-addon.cmd mouse30. Installation packages consume
assets/release/MOUSE30.DRV. Real mode continues to use MOUSE203.DRV; this
protected-mode bridge uses DPMI and is not a real-mode driver.
The test input starts at the frontend output boundary; it does not validate
physical Raw Input/capture. Enhanced-mode lifecycle verification is separate.
