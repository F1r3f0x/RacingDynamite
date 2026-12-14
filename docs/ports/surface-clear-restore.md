# Windows surface clear and recovery from loss

## Clear a surface

`Gfx_SurfaceClearNative` clears a rectangle using `pixels + 4 * (pitch_bytes * row + column)`. The original uses the DirectDraw byte pitch as a DWORD index. For a pitch of nine, a clear of two three-pixel rows zeros bytes 0–11 and 36–47. The routine reads the pixel base once and reloads the signed dimensions and pitch during traversal. A write that overlaps the surface record can change later bounds or pitch. [Original evidence](../ghidra/windows_surface_clear.md) · [Differential fixture](../../tests/surface_clear/contract.py)

Inactive records return zero. An active record in mode 0 locks for writing. Mode 1 unlocks first, then locks for writing. Other modes allow the writes to proceed with the saved pixel base. After the writes the routine rereads the mode and restores the saved mode if it changed, using unlock and a second lock when needed. The differential exercises the original and candidate with identical DirectDraw method results, checks the caller frame and record updates, and compares ordered accesses and fault prefixes. [Production C](../../decomp/src/surface.c) · [Reviewed verdict](../../tracking/behavior/0x5c3d0.json)

## Recover lost surfaces

`Gfx_SurfaceRestoreNative` visits the primary surface, five type-1 records, and twenty type-2 records in order. It tests only records whose active word equals one and responds only to the exact `DDERR_SURFACELOST` result. It reloads the interface before `Restore`, ignores its result, then marks the record. It returns zero if it attempted a restore and one otherwise. The differential exercises every slot and a callback that replaces the primary interface and enables a later record. [Original evidence](../ghidra/windows_surface_lifecycle.md) · [Differential fixture](../../tests/surface_clear/restore.py) · [Reviewed verdict](../../tracking/behavior/0x5c730.json)

Both native fixtures use the real installer and installed game dispatch with deterministic COM objects. They check the clear's byte pattern and lock calls and the restore's interface identity, call order and markers. The deliberately incorrect byte-index and active-test controls fail their respective native checks. These fixtures cover selected aliases and invalid-memory prefixes under emulation. Real driver recovery, full-size surface clears, arbitrary callback reentry and visual fidelity remain outside the contracts. [Native clear caller](../../tests/surface_clear/caller.c) · [Native restore caller](../../tests/surface_clear/restore.c)
