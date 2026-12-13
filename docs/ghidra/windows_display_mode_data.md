# Versions flanking the input and font state
The authenticated Windows image stores `1.00.0` at VA `0x4BA650` before
the input timer pair and `1.01.0` at `0x4BA6D8` after the font signature.
Each version occupies eight writable bytes including the terminator and one
further zero. Neither text has a relocated native consumer. Their placement
in the input and surface reconstruction owners follows the contiguous data.
The historical source ownership and meaning of each version are unknown.

The surface version precedes four 32-bit defaults at `0x4BA6E0`. Width and
height are 640 and 480, depth is eight, and the backbuffer count is one.
Seven original functions reference them through 75 relocated operands.
The pinned compiler retains every complete surface function when the group
of initialized objects is defined at the end of the translation unit.
The input unit retains both original m64 sentinel reads through the
COFF-private name `$T25656`.

Relative to the first timer word, both original versions and each mode field
retain their actual native offsets in the candidate layout. The first version is
placed before the map definition in the complete input owner. Moving it next to
the timer declarations instead changes two unfinished input routines. Keeping
the four explicit initializers at their earlier source location changes a
previously matched surface function. Both controls are rejected.

All seven readers use the same ordered dword accesses to the four mode fields.
At original RVA `0x5BAC6`, the fullscreen attached-surface loop compares its
incremented signed index to the live backbuffer count. The current C build
loads the count into a register before comparing. Whole-owner predicate and
branch trials can place a compare before the depth store, but introduce other
branches or materialize the predicate. The complete 1,575-byte function remains
different. The data check counts its field accesses separately.
