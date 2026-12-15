# Windows scene stop and point handlers

The point/line handlers now have complete C implementations and reviewed
[packet, depth and native-caller contracts](../ports/lisa-point-line-producers.md).
The qualification descriptions below retain the historical imported assembly
evidence. The current contracts additionally cover selected fault prefixes and
real indirect dispatch; real shade loading and raster/pixel fidelity remain
outside their scope.

Target `IGN_WIN.EXE`, SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`,
uses preferred base VA `0x00400000`. The original source names are unknown.
The FPO extents and instruction bytes are:

| RVA / VA | Size | SHA-256 | Observed role |
| --- | --- | --- | --- |
| `0x4B560` / `0x0044B560` | 11 | `fadcabffaa3f51106de072a51068210f556ca77e8cd18f1fc0f339ac6b108353` | Store one to remaining polygon count and return |
| `0x4B5E0` / `0x0044B5E0` | 165 | `2693927d01abfc3a25067b1352815ff436b9f11910a1cf4a2ad986309d75ceda` | Emit a depth-bucketed point packet and advance the polygon pointer |

Both are zero-argument callers through the existing 24-slot scene dispatch.
A fresh read-only Ghidra xref query identifies eight data slots for the stop
handler and the slot at VA `0x0049C8E4` for the point handler. Ghidra has no
defined function at the first entry; FPO extent and local instruction decoding
supply its body. The existing scene consumer decrements the remaining count
after the call, so storing one ends that submesh's polygon loop.

The point handler reads a vertex selected by the polygon's second DWORD. For
signed depth greater than 200 it writes the opcode's low word, X, Y, payload,
and zero into an existing packet, leaves packet offset 12 untouched, advances
packet and command cursors, and links the command to a depth bucket. It uses
the wrapping triple-depth arithmetic shift, optional subtraction and low clamp
when the signed object word at offset 30 is at least 100, and high clamp at
5999. It advances the polygon pointer by 12 bytes even when no packet is
emitted. Existing globals and storage own all state.

Managed differential checks compare the actual Windows and production bodies,
including ordered writes, complete test memory, register preservation, thresholds,
wrapped positive/negative depth, and packet/polygon alias cases. These are
bounded component checks. Invalid pointer fault prefixes and all possible
aliases are not established; other scene handlers remain explicit unresolved
boundaries. Native startup, menus, presentation, audio/music and races remain
unproven; DEV-016 and DEV-017 remain open.
