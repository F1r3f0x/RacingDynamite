# Windows scene line and shaded-point handlers

The point/line handlers now have complete C implementations and reviewed
[packet, depth and native-caller contracts](../ports/lisa-point-line-producers.md).
The qualification descriptions below retain the historical imported assembly
evidence. The current contracts additionally cover selected fault prefixes and
real indirect dispatch; real shade loading and raster/pixel fidelity remain
outside their scope.

The authoritative target `IGN_WIN.EXE` has SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
and preferred image base VA `0x00400000`. The original source names are not
known. FPO extents and instruction bytes identify:

| RVA / VA | Size | SHA-256 | Role |
| --- | --- | --- | --- |
| `0x4B690` / `0x0044B690` | 210 | `0b58e13905dd9a1d585863dd7056bcd9a21255a47b4a9e09afd9c758008bfd8d` | Two-vertex packet and depth-bucket insertion |
| `0x4DBB0` / `0x0044DBB0` | 162 | `accf3ddcb7a2c36c5a1e77760ad4e34487beec81fa308e1faf0d944211bc2931` | Shaded point packet and depth-bucket insertion |

Both are zero-stack-argument dispatch targets. Fresh read-only Ghidra xrefs
identify dispatch slots VA `0x0049C910` and `0x0049C8E8`, respectively. The
line handler requires wrapped signed `z1 + z2 > 400`, emits a 40-byte packet,
uses wrapped `(z1 + 2*z2) >> 4` for depth, and advances the polygon by 16
bytes. The shaded point requires signed depth greater than 200, emits a 20-byte
packet with opcode 2, and advances by 12 bytes. Both apply the original signed
object-word branch, depth clamps, command cursor updates and bucket linking.
They preserve untouched packet words and the original ordered stores.

The shade pointer at VA `0x0063B5F0` is loader-zeroed virtual `.data`. Ghidra
xrefs show reads by this and other handlers, and a write at VA `0x004190A5`
inside the unreconstructed track asset loader at `0x00418DD0`. The Lisa module
owns this single pointer; the loader still needs reconstruction and must write
it. No fabricated table or successful loader is supplied.

Managed original-versus-production comparisons cover 120 direct cases, including
thresholds, depth wrap with valid bucket indices, packet/polygon aliasing,
ordered writes, ABI-preserved registers and complete test memory. Invalid-pointer
fault prefixes, all possible aliases, the real loader and native game acceptance
remain unproven. Other scene targets, real startup, interactive menus, input,
presentation, audio/music, races and DEV-016/DEV-017 remain open.

## Complete scene packet schedules

The pinned compiler emits all five complete bodies and reproduces the
original relocation-aware instruction bytes. Identity-first Ghidra reads
agree with the authenticated PE. The dispatcher calls through the table
at VA `0x49C8E0` from VA `0x44C27E`. Ghidra references and the table
DWORDs identify the original entries.

| Handler RVA | Complete bytes | Dispatch slot VA | Polygon advance | FPO prologue |
| --- | ---: | --- | ---: | ---: |
| `0x4B5E0` | 165 | `0x49C8E4` | 12 | 19 |
| `0x4DBB0` | 162 | `0x49C8E8` | 12 | 19 |
| `0x4D3A0` | 203 | `0x49C90C` | 16 | 13 |
| `0x4B690` | 210 | `0x49C910` | 16 | 13 |
| `0x4D470` | 209 | `0x49C914` | 24 | 13 |

The symbolic register schedules preserve depth rereads, signed bias and
clamp behavior, packet writes and bucket publication before advancing the
polygon cursor. Each entry has no arguments or local stack words, saves
EBX, ESI, EDI and EBP, and uses EBP as a working register. The code-order
gate authenticates both prologue forms and the single return, including
the cursor store between restores. It verifies the complete instruction
bodies, the original FPO rows and the compiler's placeholder records.
The production link binds the recovered fields in the existing debug rows.
