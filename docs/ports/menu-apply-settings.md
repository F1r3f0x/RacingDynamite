# Applying menu settings

`Menu_ApplySettings` (RVA `0x4800`, 606 original bytes) commits 25 page selections
to the existing serialized settings object, resolves cars/names and initializes
race options. Its complete assembly-free C definition remains in
[menu.c](../../decomp/src/menu.c), with unchanged void cdecl declaration,
packed storage, aliases and build inputs. The
[behavioral record](../../tracking/behavior/0x4800.json) binds the
[replay](../../tests/menu_apply_settings/run.py) and retained proof. Use
`python tools/port_status.py` for qualified progress.

Each page pointer read, selection read and settings publication stays
interleaved. Split-screen is selection two XOR one when selection zero is one;
otherwise it is zero. Invalid difficulty selections preserve the old value.
The first car path captures selected index and split-screen before reading
the map and publishing car zero. Map indices remain unchecked, including the
existing car/network aliases at indices 12 and 15. Slots two through seven
receive their original indices.

Seven default names are scanned through NUL and copied as DWORDs followed by
remaining bytes. Destinations advance by fifteen bytes; that is a row stride,
not a copy limit. Split-screen one then copies the live player-two custom
string and rereads split-screen before deciding the active flag. The pinned
compiler emits its string intrinsics from ordinary `strcpy`. Longer names
retain spills and source aliasing. In five controlled long-default-name cases,
the last default copy changes the custom source before the later custom copy;
the latter copies the changed bytes. This is modeled malformed/shared input,
not a claim that the authentic three-character tags have longer contents.

Both six-DWORD one fills inherit DF, including backward overwrites. The existing
ordinary C direction probe selects the stride. Lap count and live difficulty
are captured before publishing the wrapped `3 - laps` result. Difficulty two
first publishes competitor count two, then reads split-screen and may publish
one; other difficulties publish six. Eight grid indices are then restored,
the network-mode alias is reread/published and dirty state is cleared. Volatile
captures replace the former two assembly schedule blocks without requiring
their register allocation or instruction sizes.

The string intrinsics also retain DF. With DF1, the original scan walks
backward and then subtracts its count from the advanced pointer. Its copied
source can therefore precede the initial string. The controlled traces check
the scan direction, first NUL, count and resulting copy address explicitly,
including reads of the authentic tag prefix and preceding pointer bytes.

The [model](../../tests/menu_apply_settings/oracle.py) compares 418 repeated
original/C cases: 408 returns and ten protected faults. It checks every mapped
byte, strict shared reads/writes, return stack and saved registers, DF and
defined x87 state. Cases include invalid/nonboolean options, car-map aliases,
custom lengths 0/3/14/15/31, long default names, wrapped lap arithmetic,
both DF values, 24 masked FP profiles, extraction aliasing and authentic
eleven-tag/pointer data. Selected backward scans also read changed bytes in
the preceding square-table pointer. Fault cases cover first/later null page,
unmapped map, null name scan and first protected name store with its DF-dependent
width. Partial memory and first fault are checked; recovery is excluded.

[Independent controls](../../tests/menu_apply_settings/original_controls.py)
verify extraction, original pointer values, live operand/publication phases,
string source changes, DF fills, option quirks, grid/mode/dirty order and fault
prefixes. The lap constant mutation from three to four changes all 408 modeled
returning results. A preliminary control assumed the custom source stayed
unchanged and failed five true-original cases; the retained corrected control
reconstructs and checks that live source, keeping every case and ordering guard.

The [native fixture](../../tests/menu_apply_settings/caller.c) runs 18,288
original/repeated-original/C scenarios through the actual `Menu_DrawPageFrame`
CALL and its following actual XOR that discards EAX. A temporary continuation
RET excludes further routing/rendering. It uses authentic current eleven
driver-tag values/pointers, bounded mapped IDs zero through seven, options,
custom-name spills, wrapped laps, map indices 12/15, both DF values and
24 masked FP profiles. Complete settings, pages, pointers and car/network data,
stack guards, saved registers, DF, physical FP state and the caller's zeroed
result are compared. Both full original phases precede C; the lap mutation
then fails the first candidate case. Every original data operand is independently
checked against the PE HIGHLOW directory, and complete native providers and
tag/pointer bytes are authenticated.

All three original direct callers discard EAX. No absolute HIGHLOW function
references were found; computed entries are not excluded. Native earlier
frame routing, subsequent rendering/file writes, malformed pointers, protection
faults, long synthetic default strings and arbitrary stack/code aliases remain
outside native coverage. The hybrid frame parent stays open. Controlled faults
do not establish exception PC, private frames or recovery. Unmasked traps,
concurrency, exhaustive states/assets, full game/timing/pixel/audio fidelity and
later commits are excluded. [Whole-game observations](../game_smoke.md) on
`bcb7c5e` precede this settings port.
