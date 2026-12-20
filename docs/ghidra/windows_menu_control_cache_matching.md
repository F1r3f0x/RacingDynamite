# VC4.2 menu control incoming-stack cache

Owner: existing complete menu.c, Menu_ProcessControls RVA10d80/1940 bytes.
Original source/TU unknown. Target SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Routine SHA256:
7adc62baa5eed800a9ea72d0f8c907879859e02c70482d7173962446ea3c5ee4.
Preflight declares this existing owner, source and RVA. Read-only Ghidra identity,
metadata, decompile, instructions and caller are retained in
`build/menu-controls-stack-next-ghidra.json`. Ghidra's1888-byte body ends at the
return4114df; the established complete1940-byte FPO extent also includes the
52-byte switch table. Full PE decode and both full complete source objects are
retained in `build/menu-controls-stack-{original,candidate}-next.txt`.
The actual caller is410a71 within Menu_UpdateVehiclePreview4109d0.

## Original word and compiler limitation

The original allocates10c stack bytes and saves four nonvolatile registers,
so its working ESP is entryESP minus11c. The numeric cache store410ed6 and
load41145c address ESP+18, exactly entryESP minus104. A nonnumeric initial item
can leave that word untouched; later comparisons can observe incoming contents.
It must not be initialized to zero or mapped to arbitrary new static storage.

The former GNU `__builtin_frame_address(0)` calls compile as unresolved external
calls under VC4.2. They do not obtain a frame address from that compiler. No
original function at a guessed address can supply this compiler operation.
The old source body is1812 bytes and cannot link.

Documented minimal assembly exception: disable frame-pointer omission only for
Menu_ProcessControls, take EBP minus100 with inline LEA into a C pointer, then
use ordinary volatile DWORD accesses through that pointer. The pinned compiler
actually emits PUSH EBP / MOV EBP,ESP, proving EBP=entryESP-4 and therefore
EBP-100=entryESP-104. The offset follows authenticated original stack arithmetic,
not a guessed compiler local slot. Frame omission is restored for following
functions. No naked wrapper, copied instruction blob, byte patch, forced padding,
new source callee or weakened comparison is used.

The existing private scratch allocation is retained. The cached C value is read
before clearing scratch and restored on both normal and key-capture returns.
The actual incoming address can lie within the new compiler's scratch array;
its transient private contents differ. This does not establish identical private
frames, arbitrary callbacks inspecting parent stacks, recursive/native history
or original instruction scheduling. Those remain unfinished. The actual routine
is1772 bytes versus1940 original, still DIFFERENT (the previous1812-byte body
was128 bytes short; the current body is168 bytes short). Removing the invalid
external restores a real source operation and advances production linking; it
is not reported as a closer byte match or complete function certification.

## Four recovered global correspondences

All remain in their existing menu-owned backing; no duplicate storage is added.
Original absolute/indexed instruction operands establish:

| COFF name | Original VA | Evidence |
| --- | --- | --- |
| _g_menuActiveKeys | 4c4e54 | pointer load410dcf/410eae |
| _g_menuVehiclePrevSelection | 4c4e44 | DWORD selection publication410ec5 |
| _g_menuVehiclePreviewMode | 4c4e58 | word mode comparisons410e18/410e22/410ea0 |
| _g_menuScanText | 4932c8 | indexed byte lookup410e35 |

Initial values are four zero bytes, four zero bytes, two zero bytes, and the
complete84-byte scan map respectively. Source definition widths, logical
BSS/COMMON extents and all84 initialized scan bytes are checked against the
original before accepting these correspondences. These were previously absent
from matching.json; a source address comment alone was not used as proof.

## Focused current execution and remaining scope

Actual complete menu object9abe8005b6b745f4915da879e686e52a, SHA256
5f9a00ecd1547d99b2655fc0478cad527d3ff6f3747e2dbf86b2b62f523fff03,
passes3096 original/compiled execution pairs and64824 checks in the retained
`build/menu-cache-emulation/957d8ad9a334467ea60e526330e20854` probe/result.
It executes the entire controls function and actual Menu_ConsumeControlFlag
child, with source execution forbidden from entering original code. There are
no modeled callbacks, substitute helpers or default CRT. Test relocation is
ordinary COFF execution placement, never a production instruction-byte patch.

Tests cover all256 key-capture scan codes with NULL, rejected and accepted key
masks; idle scans; six incoming cache values/four stack alignments; actual
entryESP-104 read and final restoration; complete public fixture state, key
consumption, editor output/mode, immediate-return preservation of later flags,
nonvolatile registers, ESP and DF. This focused emulation does not cover numeric
navigation/refresh, real callbacks, arbitrary private-frame inspection, native
caller history, whole menu/game acceptance or executable equality. Historical
modeled contracts are not fresh evidence for this revision.

All110 other menu instruction bodies/references, runtime data and other64 complete
production units must remain unchanged in full and actual-index rebuilds.
The normal completion/tests/audits/exports and staged commit gate remain required.

## Pure C review at RVA 0x10d80

The [behavioral review](../../tracking/behavior/0x10d80.json) supersedes the
LEA exception above. The pinned VC4.2 C frame puts the volatile scratch
array at EBP−0x114 and its sixth word at EBP−0x100. Both the numeric store
and the later comparison use entry ESP−0x104. This intentionally relies on
the pinned compiler's treatment of uninitialized automatic storage. Other
compilers and unrelated private stack contents are outside the contract.

When moving from a nonnumeric item to one holding 8, the original issues
four widget refreshes if that incoming word is 8 and five otherwise. The
[preview call tests](../../tests/menu_controls/run.py) seed the word and
its neighbors at four alignments. They also compare signed navigation,
numeric wrap and clamp, editor entry and commit, callbacks and all capture
scans. Capture returns immediately even when its mask rejects a key,
leaving a later flag pending. The flag reader runs directly. Transition,
save, drawing and user callbacks are modeled at their call boundaries.

The [native driver](../../tests/menu_controls/caller.c) runs the preview
update through the maximum action and checks wrap and key capture directly.
Changing the maximum action to select the minimum must fail both controls.
These cases do not establish the distribution of prior stack values in play,
arbitrary callback effects, malformed pointer behavior or rendering fidelity.
