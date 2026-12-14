# Ignition (1997) .POS Scenery Object Animation Format

## Overview
`.POS` files (e.g. `LEVELS/<TRACK>/<TRACK>.POS`) define position and orientation keyframe animation tracks for dynamic scenery objects (e.g. ski lifts, boats, airplanes, rotating windmills, flags, and stadium blimps).

The Windows game loads positions from the file and replaces them with
cyclic differences in memory. The zero-based object index comes from the
corresponding placement (.PLC) file. A track with a keyframe stream can
still be inactive in the scene.

---

## File Structure & Memory Layout

A `.POS` file consists of two sections:
1. **Object Offset Table**: An array of `int32_t` entries, one per object in `.PLC` (`plc->count`).
   - If an object is static, its entry is `-1` (`0xFFFFFFFF`).
   - If an object has animation keyframes, its entry is a relative dword offset $D$ such that the keyframe track begins at:
     $$\text{byte\_offset} = (\text{object\_index} + D) \times 4$$
2. **Keyframe Track Streams**: Sequences of 24-byte keyframe records preceded by a header.

```c
#pragma pack(push, 1)

// Ignition .POS Keyframe Record (24 bytes)
typedef struct {
    int32_t pos_x;            // 0x00: X position before preparation
    int32_t pos_y;            // 0x04: Y elevation before preparation
    int32_t pos_z;            // 0x08: Z position before preparation
    int32_t rot_x;            // 0x0C: X parameter in tenths of a degree
    int32_t rot_y;            // 0x10: Y parameter in tenths of a degree
    int32_t rot_z;            // 0x14: Z parameter in tenths of a degree
} PosKeyframe;

// Ignition .POS Track Header (8 bytes)
typedef struct {
    int32_t frame_count;      // Total animation keyframes in track
    int32_t current_frame;    // Playhead index (0 during loading)
    // Followed immediately by PosKeyframe[frame_count]
} PosTrackHeader;

#pragma pack(pop)
```

---

## Preparing and playing a cycle

[Stage three](../../decomp/src/race.c) calls
[the preparation routine at VA 0x4356D0](../../decomp/src/pos_animation.c).
It saves the first position and replaces each position with the current
value minus the next one, wrapping at 32 bits. The final position uses the
saved first one as its successor. Angle parameters stay in place.

[Game_StateDispatcher](../../decomp/src/game_state.c) calls the playback
routine at VA 0x4357A0 on a timer. It skips static entries and descriptors
whose state differs from 1. For an active entry it resets the playhead only
when it equals the frame count, subtracts the current deltas from the object
coordinates and copies the three parameters. A signed parameter of at
least 3600 loses one revolution. For example, 7201 becomes 3601, and a
negative value stays negative.

The game asks [Lisa_UpdateObjectSpatialGrid](../../decomp/src/lisa3d.c)
to apply the pose. A nonzero result logs the Swedish move error. Playback
increments the live playhead after that call even on failure. Consequently,
the playhead can equal the frame count between updates.

[The comparison](../../tests/pos_cycle/animation.py) covers arithmetic
wrap, changing counts, overlapping records, invalid inputs up to the first
fault, and the ordering of frame, descriptor and grid operations.
[The native driver](../../tests/pos_cycle/caller.c) crosses a cell boundary
in both directions and then starts another cycle.

## Windows disc inventory

The [asset check](../../tests/pos_cycle/disc_cases.py) reads each paired
PLC count and POS offset table on the authenticated data track. The files
contain 73 streams and 22,447 frames. Every on-disc playhead starts at zero.
The counts describe available streams, independent of which objects the
game activates. The check compares preparation against both the original
and a separate calculation, then exercises first-frame and wraparound
playback with active test descriptors and a controlled grid call. It does
not establish visual fidelity or exercise every frame in live play.

| Track | Bytes | PLC entries | Streams | Frames | Observed stream lengths |
| --- | ---: | ---: | ---: | ---: | --- |
| AUSTRIA | 112,356 | 321 | 21 | 4,621 | 201, 401 |
| BRAZIL | 12,428 | 315 | 4 | 464 | 111, 121 |
| CANADA | 120,216 | 282 | 9 | 4,959 | 551 |
| CARIB | 78,236 | 343 | 8 | 3,200 | 400 |
| ICELAND | 8,060 | 247 | 2 | 294 | 143, 151 |
| JAPAN | 124,204 | 451 | 18 | 5,094 | 45, 351 |
| USA | 92,540 | 223 | 11 | 3,815 | 45, 231, 251, 281, 301, 341, 1201 |
