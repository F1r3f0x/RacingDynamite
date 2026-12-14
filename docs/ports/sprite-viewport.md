# Windows sprite and triangle viewports

## Configuring the surface

[Gfx_SpriteConfigureNative](../../tracking/behavior/0x56f60.json) first publishes the sprite pixel pointer. It then reads the stride, width, height and option before writing any of those four values. It accepts negative and zero sizes. The function resets both the sprite clip and the triangle viewport to the full surface, then publishes the triangle pixel pointer, row stride and height. It returns one.

Integer boundaries also have fixed-point copies. The conversion shifts left by eight bits and keeps the low 32 bits. A width of 16,777,217 therefore has a fixed-point right edge of 256.

The [comparison](../../tests/sprite_viewport/contract.py) changes the remaining arguments during the first store and changes the option again during the stride store. The game uses the first replacement option. A draft that read the option late failed the access comparison. The guarded stack cases verify that a missing later argument can leave the new pixel pointer visible without updating the dimensions.

## Applying a clip

[Gfx_SpriteSetClipNative](../../tracking/behavior/0x57020.json) requires nonnegative left and top coordinates, strictly greater right and bottom coordinates, and far edges no larger than the configured width and height. Checks use signed arithmetic. Rejection returns zero and changes neither set of bounds. Success writes eight sprite fields and eight triangle fields before returning one.

The right and bottom arguments are read repeatedly. In a controlled test the arguments change during the sprite bottom store. The integer triangle bounds use the new right and bottom, while the fixed-point copies retain the earlier values. The [original analysis](../ghidra/windows_viewport_setters.md) describes the order of these accesses.

The [native fixture](../../tests/sprite_viewport/caller.c) uses the game's state setter and getter. Restoring an invalid clip still returns one because the setter ignores the rejected clip. The full surface configured first remains in effect. Replacing the triangle row stride with the width or copying the right bound into the bottom field fails the native checks.

Coverage includes ordinary surfaces, selected aliased restore records, signed and wrapping limits, argument changes and partial faults. It excludes rendering, device setup, private stack aliases, volatile registers at faults and operating system exception handling.
