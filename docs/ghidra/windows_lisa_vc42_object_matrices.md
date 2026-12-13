# Windows LISA object matrices: guarded VC4.2 recovery

Owner: `lisa`, complete production TU `decomp/src/lisa3d.c`. Scope:

| Function | RVA | Bytes | SHA-256 of authenticated code |
| --- | --- | --- | --- |
| `Lisa_TransformObjectVertices` | `0x4a900` | 1300 | `3e2cb3cf73fc66ccf2f83d82817c689b9433e944aa4a3d320a2a886cfce61d2d` |
| `Lisa_TransformObjectVerticesPanorama` | `0x4ae20` | 1295 | `77d2b866ec3810e1622b14dc771dbff145363c973e500a1c237b9ab82ab3c32a` |

Target Windows PE SHA-256:
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
The project-local Ghidra session reported this identity with `get_program_info`
before successfully disassembling both functions and retrieving their xrefs.
The normal camera transform calls its object child at `0044a272`; panorama
calls its child at `0044a7a3`. Authenticated PE disassembly independently
confirms both calls and arithmetic ranges. Existing five-argument cdecl entries,
code extents, hashes, ownership and layout assertions are unchanged.

## Original arithmetic and retained behavior

The original captures the cosine-backing pointer at VA `0063b5f8`, then the
sine-backing pointer at `0063b5f4`. Table indices are `5400-pitch`, `5400-yaw`,
and `1800+roll`. Original angle normalization and wrapping stay in C. Table
loads are cosine pitch, cosine yaw, cosine roll, sine pitch, raw sine-roll bits,
then sine yaw. Sine-roll bits are first moved as an integer into the local slot;
the later `FLD m32` performs their floating conversion at the original point.
Both pointers are now captured once as observed, rather than re-read for every
table access. Named index arithmetic and backing pointers replace private
register addressing; the actual binary32 loads remain explicit.

Normal arithmetic at `0044aaed..0044ad0e` and panorama arithmetic at
`0044b00d..0044b22e` retain the x87 register-stack sequence. Named float locals
replace only the original binary32 spill slots:

| Original ESP-relative slot | Named value |
| --- | --- |
| `+10h` | raw sine-roll bits / `roll_sine.value` |
| `+18h`, `+1ch`, `+20h` | `a`, `b`, `c` |
| `+24h`, `+28h` | `d`, `e` |
| `+30h`, `+34h`, `+38h` | `g`, `h`, `i` |
| `+3ch` before conversions | `product` |

The product store at `0044ab4d` / `0044b06d` is `FST`, not `FSTP`: the
unrounded value remains live while a rounded copy is reloaded for a different
term. Three extended values remain below all nine conversion operands. In
particular the third column's sine-pitch term uses `FMUL ST(5)` after the
observed loads. The original mathematical block starts with five x87 values,
reaches a maximum of seven, and returns to zero after nine `_ftol` calls and
three final `FSTP ST(0)` instructions. A stack-depth audit of the authenticated
instructions confirms these counts; it does not prove emitted COFF equality.

Each coefficient loads the original camera-matrix elements at VA `004cdce8`
through `004cdd08`, in the original order, then uses the two observed popping
additions. Assembly offsets are byte offsets into the existing float array;
the existing `Lisa_Float32` assertion remains active. The normal coefficient 7
loads `b*M6`, `e*M7`, `h*M8`, combining the first two before the third.
Panorama loads `b*M6`, `h*M8`, `e*M7`, combining the first two before the third.
The two sequences remain separate. No common C formula substitutes for their
rounding and nonfinite operand order.

The pinned `_ftol` at VA `0046950c` consumes ST(0), returns signed64 EDX:EAX,
and preserves the lower x87 stack; only its low DWORD is stored. C retains the
nine integer matrix stores, existing wrapped translation and vertex loops,
projection/division behavior, shared-state publication order and return values.
The three final discarded x87 values precede the last integer store as in the
original. No prologue, raw instruction bytes, or full-function assembly body is
copied. The exception is the documented math block: VC4.2's eight-byte C
`long double` cannot represent these retained extended intermediates and
deliberate binary32 spill points.

## Current evidence limits

Focused comparison compiles the complete production TU with the pinned compiler.
Both entries remain blocked by the unchanged extended-precision assertion,
with the three pre-existing prototype warnings. No function object match or
runtime acceptance is claimed. Old scene/panorama behavioral reports remain
historical and do not establish a current byte match.

Five functions still require precision recovery: perspective gradients/rows,
visibility collection, and normal/panorama camera transforms. Once those are
recovered, inspect complete-TU COFF instructions, reference mappings and local
allocation before claiming matches. Production linking and executable equality
remain unfinished.
