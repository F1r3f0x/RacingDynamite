# Windows LISA camera matrices: guarded VC4.2 recovery

Owner `lisa`; complete production TU `decomp/src/lisa3d.c`. Affected extents:

| Function | RVA | Bytes | Authenticated code SHA-256 |
| --- | --- | --- | --- |
| `Lisa_TransformVertices` | `0x49e70` | 1366 | `c9f45122e7a190663490e3f2475aebf2e945d0f3188e4c4f91158699bf9e3a67` |
| `Lisa_TransformVerticesPanorama` | `0x4a3d0` | 1318 | `36069b4fbc9112dfd91dc2c967cac77bdc641df11b0c5fb45a3804975791c33b` |

Target Windows PE SHA-256:
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
The separate project-local Ghidra session called `get_program_info` before
successful disassembly and xref inspection. Authenticated PE instructions
independently confirm the sequences. The scene calls the normal routine at
`00446738`; normal conditionally calls panorama at `00449eb4` when the signed
projection-X setting exceeds 300. The existing object-child calls at `0044a272`
and `0044a7a3`, extents, hashes, ownership and layout assertions are preserved.

## Original instruction details

Normal begins with `FLDZ; FCOMP [camera+30h]`, writes orientation-mask zero,
then reads `FNSTSW AX` and tests bit 0 of AH. Only a clear C0 sets mask -1.
The source now names this status operation, preserving unordered comparisons
and its position before the mask write. It retains the early projection-X
read used by the panorama branch and normal scale. Zoom is subsequently read
through the initially captured camera as in the original.

Both paths load and multiply pitch before publishing screen X, compute pitch
cosine before publishing screen Y, and then perform the separate yaw/roll
`FCOS` and `FSIN` operations in their observed `FXCH` order. Signed projection
settings are negated with 32-bit wrapping and loaded with `FILD`. Negative X
is multiplied by camera zoom, then by the path's scale constant; negative Y
is multiplied by that constant. Roll cosine and both scales spill to binary32.
The existing checked camera offsets and `Lisa_Float32` assertion remain active.

The normal product spill at `00449fa7` is `FST m32`, leaving its extended value
live for the next multiply. Panorama instead uses `FSTP m32` at `0044a4c4`,
then reloads it at `0044a4c8`. These paths retain their different operations,
including the matrix-row and depth-term operand order. Matrix stores are:

| Path | Element order at VA `004cdce8 + 4*index` |
| --- | --- |
| Normal | 0, 1, 2, 3, 4, 6, 7, 5, 8 |
| Panorama | 0, 1, 2, 3, 4, 7, 6, 5, 8 |

The first matrix element is loaded while later elements are still being
calculated. The nine `_ftol` calls keep the original ordering of loads and
translation-matrix stores at VA `004cdc60..004cdc80`, including a following
float load before the preceding integer store where present in the original.
The helper at VA `0046950c` consumes ST(0), returns signed64 EDX:EAX and
preserves the lower stack; these callers consume only the low DWORD.

A stack-depth audit of the original arithmetic (`00449ee0..0044a0ce` and
`0044a3f6..0044a5f7`) reaches seven entries. Normal has zero entries left after
the nine conversions; panorama retains one. That panorama value survives the
six camera-position integer/fraction conversions and origin X/Y calculations.
It is discarded at `0044a6f8`, before the origin-Z publication. The source
retains this otherwise unused value and discard rather than clearing it early.

Each position component is loaded from the freshly read camera, converted to
a signed integer low DWORD, then re-read for `FILD integer; FSUBR position;
FMUL 4096.0; _ftol`. The C loops retain wrapping origin calculations, visible
object/submesh publication, actual child calls and vertex projection. The
vertex loops themselves are unchanged. The panorama post-division factor four
and normal return convention are unchanged.

Authenticated typed double operands:

| VA | Little-endian bytes | Value |
| --- | --- | --- |
| `0047ae68` | `0662b70371985cbf` | `-0.0017453292519943333` |
| `0047ae70` | `0000000000009040` | `1024.0` |
| `0047ae78` | `0000000000001041` | `262144.0` |
| `0047ae80` | `000000000000b040` | `4096.0` |
| `0047ae88` | `0000000000007040` | `256.0` |

This named x87 math/status exception follows original instructions: VC4.2's
eight-byte C `long double` and unavailable GNU builtins cannot express the
retained extended stack, intentional binary32 spills, and original status
test. It contains no copied instruction bytes, prologue or whole-function
assembly substitute. Integer flow, state and projection remain typed C.

## Current validation limits

Focused comparison compiles the complete production TU with the pinned compiler.
Both routines remain blocked by the unchanged precision assertion and have no
current COFF match claim; three pre-existing prototype warnings remain.
Old behavioral scene/panorama reports are historical, not current byte evidence.

Three functions still require precision recovery: perspective gradients,
perspective rows, and visibility collection. After they are recovered, inspect
actual complete-TU COFF instructions, relocations and allocation before claiming
these routines match. Production linking and executable equality remain open.
