# Windows raster command dispatcher: entry analysis

## Public menu and race bridges reconstructed, 2026-10-29

Both authenticated32-byte public wrappers are now actual C89 production
functions in their existing menu/race modules: `Menu_ExecuteRasterCommands`
RVA0xC720 and `Race_ExecuteRasterCommands` RVA0x38030. Each forwards the one
cdecl context pointer to the real Lisa hub and returns its EAX status. The
script-frame and scene-reset callers now pass the existing shared context
directly; the weak unavailable public-bridge bodies are removed. No state,
renderer, widget or successful null-pointer replacement is introduced.
Earlier analysis-only statements below describe the historical hub feature.

Fresh Ghidra body ranges agree with the recorded32-byte extents. Its guessed
two-argument fastcall signatures remain rejected: local stack loads, one direct
CALL at entry+13 to44F0E9, caller stack cleanup, plain RET and native contexts
establish the actual single-argument cdecl interface. The code hashes in the
entry table below remain unchanged. DEV-007 adapts private ESI transfer and
redundant original saves to ordinary C calls; all four nonvolatile registers,
stack and EAX are checked on both original and rebuilt public entries.

`uv run tools/verify_lisa_raster_bridges.py --record` compiles complete menu,
race and Lisa modules directly. The focused binding uses provisional Clang
Win32 GNU ABI with function/data COMDATs for menu/race and existing GCC x87
Lisa settings. Ordinary LLD section liveness removes unrelated module paths.
COFF resolves even dead-path symbols before discarding them, so an explicit
nonreturning unresolved-boundary object supplies that intermediate resolution.
The verifier rejects any such boundary surviving in the final linker map.
The native result archive retains that map, generated boundary source and
inventory. None is an implemented dependency or a success-returning fake.
Final imports are exactly the six existing real MSVCRT functions and UCRT
x87 query; the unrelated Win32 import is discarded as well. No original body
is extracted or patched, and no unresolved-symbol linker override is used.

Each public bridge has103 differential and103 native roots through the actual
hub and all14 drawing-handler bodies: all23 slots, mixed/random/reversed lists,
invalid early exits, null/partial/list/packet faults, self-overwritten unread
list tails,320x200/640x480 viewports and masked floating-control cases. The
combined roots observe1,183,698 ordered emulated events,58 faults,292 actual
perspective-row entries and206 actual hub calls. All selected shared state
and the full1MiB arena compare. Native HIGHLOW/forced-DLL relocation, owned
thread contexts and two hardware breakpoints verify true hub/row entries
without changing original instructions. Root counts are per routine and
must not be added to constructor/child result counts as extra unique cases.

Existing producer unit contracts still hook public calls as explicit modeled
boundaries, now at the real named bridge symbols. Their unavailable Lisa
bindings cannot return successfully if accidentally executed. This new bridge
contract executes the real hub and children; producer-frame/scene-reset and
full game acceptance remain separate integration work. DEV-008 extra CRT/MXCSR
reset effects, original toolchain/Win95 support, private fault machine-state
and volatile-register equality, arbitrary image aliases/concurrency and
unchecked foreign targets retain the existing limits. Full114 execution,
fidelity/export/staged checks are required before this feature is complete.


Target: `Ignition/Ignition/IGN_WIN.EXE`, SHA-256
`7665E4E736BFD6C90790CEDBB27E2DE7E98A167374EB77933533C54EF0DC8782`,
preferred image base `0x00400000`. The local fingerprint was verified by
`uv run python tools/decomp_doctor.py --probe-ghidra`. The active Ghidra
program is the user-provided operating assumption; the reachable service does
not establish its identity independently.

## Entry and local control flow

The private entry is RVA `0x4F0E9`, VA `0x0044F0E9`. Calls at VA
`0x0040C72D` and `0x0043803D` are preceded by loading ESI from the first
cdecl wrapper argument. The preceding rasterizer initializer returns at
`0x0044F0E8`; this entry begins with PUSHAD. The table-driven handlers and
continuations are noncontiguous, so no total function extent or routine hash
is asserted here. The following is a bounded static analysis, not a completed
reconstruction or proof of all handler behavior.

## Authenticated public entry bridges

The menu and race bridges each have a complete32-byte extent, with one direct
call to the private dispatcher. Fresh local decoding and Ghidra body ranges
agree on these boundaries:

| Reconstruction role | RVA / VA | Exclusive end VA | SHA256 |
| --- | --- | --- | --- |
| Menu bridge | `0xC720` / `0x40C720` | `0x40C740` | `ed481d7acc1c5079ea26a65369e1b8b7bd9057dc3b451a86be825b2749b03817` |
| Race bridge | `0x38030` / `0x438030` | `0x438050` | `db7a1f97ae4459a820c59c5597621044162e769bd3e5d2e87ab9ef78b6d8f91e` |

Both establish EBP, allocate one stack DWORD, save ESI/EDI twice, load ESI
from `[EBP+8]`, call44F0E9, save EAX in the local DWORD, restore the saved
registers, reload EAX and return with a plain RET. The public interface is a
single cdecl context pointer; the inner interface passes that pointer in ESI.
The dispatcher status is returned in EAX. Ghidra's guessed two-argument
`ulonglong __fastcall` signatures are not ABI evidence. Original source
filenames and compiler identity remain unknown. These bridge records began as analysis only; the current reconstruction and
actual execution contract are documented above.

## Pending implementation review

An unfinished local dispatcher draft was reviewed on2026-10-29 and preserved
under `build/workflow/resume-oct29/` before removing its incomplete production
wiring. It implemented only opcodes0/1/2/17/18/19/22 and returned `-1` for
valid opcodes7/11/12/13/15/16/20/21. Its null-context/null-list success guards
and out-of-range default return also differed from the original unchecked
loads/table jump. Signed C increments/shifts did not establish the original
wrapping behavior. No passing compiler, emulator or native evidence existed
for that draft, and it is not a reconstructed dispatcher. This review does
not replace the missing handlers with an error or success substitute.

Retain the committed shared context and existing handler reconstructions.
Recover the remaining original handlers, then implement the complete kernel
and these bridges with actual validation. No new runtime proof is claimed by
this static review; existing historical contract manifests remain unchanged.

At entry the code stores ESI at `0x0049C9E4`, reads the command-list pointer
from context offset 0 into EDI and stores it at `0x0049C9E8`. It copies context
DWORDs at offsets 4 and 12 into framebuffer `0x0049C9F0` and lookup pointer
`0x0049C9F8`; offset 8 is not read by this entry sequence. Context offsets
16, 20, 24 and 28 are copied to integer viewport cells `0x0049C9FC` through
`0x0049CA08`. It also writes copies and 8.8 bounds as follows, with ordinary
32-bit wrapping for increments and shifts:

| VA | Value |
| --- | --- |
| `0x0049CA0C`, `0x0049CA10` | left, top |
| `0x0049CA14`, `0x0049CA18` | right + 1, bottom + 1 |
| `0x0049CA1C`, `0x0049CA20` | left << 8, top << 8 |
| `0x0049CA24`, `0x0049CA28` | ((right + 1) << 8) - 1, ((bottom + 1) << 8) - 1 |
| `0x0049CA2C`, `0x0049CA30` | left << 8, top << 8 |
| `0x0049CA34`, `0x0049CA38` | (right + 1) << 8, (bottom + 1) << 8 |

At `0x0044F17D` the hub reads a pointer from EDI, publishes it at
`0x0049C9EC`, increments EDI by four, and returns zero after POPAD if the
pointer is null. Otherwise it reads the packet's first DWORD and jumps through
`[0x004ABE10 + opcode * 4]`. There is no bounds check in this hub. The table
contains the following 23 initial target VAs, read from the authenticated PE:

| Opcode | Target VA | Opcode | Target VA | Opcode | Target VA |
| ---: | --- | ---: | --- | ---: | --- |
| 0 | `0x00454548` | 8 | `0x0044F19A` | 16 | `0x00452ECB` |
| 1 | `0x00450630` | 9 | `0x0044F19A` | 17 | `0x0044F1A8` |
| 2 | `0x00453790` | 10 | `0x0044F19A` | 18 | `0x0044F1C2` |
| 3 | `0x0044F19A` | 11 | `0x00451747` | 19 | `0x0044F1CF` |
| 4 | `0x0044F19A` | 12 | `0x004549A3` | 20 | `0x0044F1D6` |
| 5 | `0x0044F19A` | 13 | `0x0044F1FB` | 21 | `0x0044F1D6` |
| 6 | `0x0044F19A` | 14 | `0x0044F19A` | 22 | `0x0044F1B5` |
| 7 | `0x0044F1A1` | 15 | `0x00450693` | | |

The target `0x0044F19A` restores the saved registers, returns `-1` in EAX,
and does not continue to later commands. Targets `0x0044F1A8`, `0x0044F1B5`,
`0x0044F1C2` and `0x0044F1D6` save EDI, push ESI for a cdecl child, restore
the stack and cursor, and jump back to the hub. The target `0x0044F1CF` calls
`0x00454604` before rejoining the hub. Existing handler evidence is linked from
[the point commands](windows_lisa_point_commands.md),
[the clear command](windows_lisa_clear_command.md),
[the lookup triangle](windows_lisa_lookup_triangle.md), and
[the textured parents](windows_lisa_textured_parents.md).

## Integration implications and limits

Menu owns one 32-byte `MenuRasterContext` at original VA `0x00498730`.
Its framebuffer member is shared by menu and race, and the original PE's
initial DWORDs are `0, 0, 0, 0, 0, 0, 319, 199`. The menu's write to
`0x0049CA34` uses Lisa's existing `g_lisaRasterClipRightBound` backing cell.
The independent menu and race harnesses use this same record layout; their
modeled dispatcher boundaries still do not exercise the real hub. The menu
contract compares initial bytes and alias addresses, while existing menu and
race differential suites check affected writers. Shared-module compilation and
the full verification suite also cover this integration change. Other
handler targets, context aliases, original fault ordering, invalid opcodes,
callbacks and live register dependencies still require investigation. This
analysis alone does not establish compilation, differential emulation, native
execution, instruction equality, presentation, or playable game behavior.

## Complete hub extent recovered, 2026-10-29

Fresh local table-driven CFG traversal authenticates dispatcher RVA `0x4F0E9`
as 250 contiguous bytes and 81 instructions, exclusive end VA `0x44F1E3`,
SHA256 `578f6ca114d1b14b1bacbbc0acb81292b6eb78033e65ec76d141f3fd56217ac5`.
All decoded instructions are reachable from entry through the actual23-entry
jump table, including the error return and six local call wrappers. Eight
external threaded handlers are excluded from this extent. INT3 at44F1E3,
the independent helper44F1E4..1FA and opcode13 at44F1FB are excluded.
Ghidra's entry body stops at44F199 and is insufficient alone for this boundary.
Opcode15 is450693 (the earlier table omitted its row); opcode19 calls454604,
the actual lookup-triangle parent. This extent analysis alone adds no execution
or reconstruction status. The existing reconstructed handler contracts remain
separate from the pending complete hub validation.

## Complete C89 hub and real execution, 2026-10-29

The250-byte hub is now reconstructed as `Lisa_ExecuteRasterCommands` in the
existing production Lisa module. DEV-007 adapts private ESI/PUSHAD entry and
threaded continuations to one C89 context argument and a status return.
It composes all14 real handler bodies; no substitute handler or successful
null-context/list fallback is used. At hub completion the public bridges remained analysis only; their subsequent
reconstruction and actual execution contract are documented above.

New Lisa-owned publications are context49C9E4, initial list49C9E8 and current
packet49C9EC. The32-byte shared context layout is reused directly. All existing
framebuffer, lookup, integer/exclusive/inclusive/fixed clip cells retain their
same backing. Context+8 and49C9F4 are untouched. Right/bottom increment and
8-bit shifts wrap as DWORDs, with original interleaved publication order.
The initial list publication remains the original list, not the live cursor.
Each next packet is fetched after the previous handler; null is published
before return0. All eight defined invalid slots return-1 immediately.

The23 original table slots are HIGHLOW-relocated code pointers. DEV-009 uses
immutable semantic roles for their verified target identities, following the
existing internal span/line-table representation. Indexing still performs an
unchecked DWORD-scaled read; unknown roles retain an instruction target rather
than an invented success/error guard. Out-of-table values, modified tables and
foreign private-register targets remain unsupported, not claimed equivalent.

`uv run tools/verify_lisa_dispatch.py --record` compiles the entire production
C89 Lisa object and exercises the original and rebuilt hub through actual
children. The103 emulated/native root pairs include all23 slots, all14 handler
bodies, mixed/reversed/random command lists, repeated perspective commands,
320x200/640x480 viewports, wrapped boundary publications, six masked x87 modes,
null context/list faults, partial context reads, packet/list faults after a
successful command, and a clear command overwriting its unread list tail.
All1MiB arena bytes and selected shared state compare, including public write
order, arena read/store order and real handler entry order in emulation.
The guarded cases retain29 actual faults, and hardware row-entry observations
agree on146 row calls. Counts/selected state bytes are recorded by the verifier.

The reciprocal table, width steps, row offsets and workspace pointers are
explicit valid fixtures already covered by their own constructor contracts;
the perspective table constructor executes real original/rebuilt code before
each root. Tests do not pretend to execute the entire startup chain. Only the
verified span target-role table and quad temporary's self UV pointer undergo
symbolic relocation normalization; arbitrary numeric operands are not erased.

Native probes map a disposable original PE with actual HIGHLOW relocations and
force the rebuilt DLL away from its preferred base. Owned thread contexts
check stack/nonvolatile ABI, EAX statuses, state/whole-arena results, protected
memory prefixes and x87 control/tags; a hardware execution breakpoint counts
actual perspective rows without patching original instructions. Private
scratch GPR/flags/FP-stack/stack fault equality and extra original PUSHAD
volatile-register preservation are not C89 ABI claims. Initially empty x87
stacks/masked exceptions are the supported scope. The real modern CRT/UCRT
adapter's extra MXCSR/private effects remain measured DEV-008 limitations.

The full registry has113 contracts. Native full-game startup, menus,
presentation, input, audio and races remain open, as do original compiler,
Windows95 compatibility and raw/instruction/linked equality. Next validate
actual menu/race bridges against this real hub, then scene/frame orchestration.

## Dispatcher and lookup-table storage

From VA 0x49C9E4 to 0x4ABE10 (exclusive), the authenticated PE contains
62,508 zero bytes of writable, file-backed data. The context, list and
current command are published by the dispatcher at 0x44F0EA, 0x44F0F2
and 0x44F17F. Its framebuffer, lookup pointer, integer viewport and
fixed-point bounds precede the rasterizer dimensions at 0x49CA3C and
0x49CA40. The 600 DWORD row offsets begin at 0x49CA44. The 15,002
DWORD reciprocals at 0x49D3A8 end immediately before the command
dispatch table. The four bytes at each of 0x49C9F4 and 0x49D3A4
are preserved. No original HIGHLOW operand addresses either interval.

The original has 478 relocated operands pointing into the span, in
41 LISA and two menu functions. Menu_DrawCarModel at 0x40C6EF and
Menu_RenderScriptPlayerFrame at 0x40C7DB both publish the exclusive
fixed-point right bound. The initializer at 0x44F070 writes the shared
dimensions and fills both tables. No base relocation originates in
the span. The pinned data producer checks all 19 typed offsets as
well as the total extent.
