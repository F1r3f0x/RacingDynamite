# Windows CRT initializer integration contract

A provisional executable-only bridge now supplies the precision and menu
constructor steps; see [bridge evidence](windows_crt_startup_bridge.md). The
remaining original CRT and whole-game startup limitations below still apply.

Analysis date: 2026-10-19. Target is the authentic standard Windows PE,
915,968 bytes, SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
All addresses below are preferred VAs at image base `0x00400000`; subtract that
base for RVAs. Local PE instructions, FPO extents, relocations and initialized
virtual image bytes are the primary evidence. Ghidra MCP was restarted by the user during this analysis. Fresh bounded
responses corroborate the floating dispatch stores and __cinit table order.
Ghidra has no function at 0x0046A6A0; its complete local FPO extent/instructions
provide that routine evidence. Active-program identity remains the user-provided
assumption, independently supplemented by the local target fingerprint.

## Required order before the application entry

The PE entry at VA `0x00469950` calls heap initialization (`0x0046AE90`),
low-level descriptor initialization (`0x0046EF10`), multibyte initialization,
argument/environment setup, and then `__cinit` at `0x004697B0`. The bounded entry
inspection establishes these calls, not a newly recovered full SEH entry extent.
`__cinit` has a complete 48-byte FPO extent, SHA-256
`d5adc5e6da278b1ff9d28c0687fcbc99db17c4f23089f2723b3f3c97db64cffa`.
Its instruction sequence establishes:

1. Read optional function pointer at `0x004BB0A0`; the original initialized value
   is `0x00469540` (`__fpmath`). Call it when non-null.
2. Call `__initterm(0x0047C00C, 0x0047C014)`.
3. Call `__initterm(0x0047C000, 0x0047C008)`.

`__initterm` at `0x004698F0` has 32-byte FPO extent, two stack arguments and plain
RET, SHA-256 `f5d80d95d8cb942e4c919226a105ed9e8c7cac1e8df6faa1b4dd4e732fa62e87`.
It iterates DWORD pointers in a half-open interval, skips null entries and calls
non-null entries with no pushed arguments. End-before-begin is an empty interval.

| Table slot VA | Initialized pointer | Meaning |
|---|---|---|
| `0x0047C000` | zero | first table sentinel |
| `0x0047C004` | `0x00402970` | already reconstructed Menu_InitModelDataThunk |
| `0x0047C008` | zero | exclusive end sentinel |
| `0x0047C00C` | zero | second table sentinel |
| `0x0047C010` | `0x0046A6A0` | CRT stream table initialization |
| `0x0047C014` | zero | exclusive end sentinel |

The second table is visited first. Merely calling reconstructed WinMain from a
modern host would omit the game constructor unless it is explicitly wired into
startup. Reusing a modern CRT is the existing project strategy; that does not
justify transplanting this old CRT's private stream pointers into another runtime.

## Stream-table initializer, RVA 0x6A6A0

New semantic name: `Crt_InitStreamTable`; the original symbol spelling is unknown.
FPO tuple `(193,0,0,264)` gives193 bytes, zero local/argument DWORDs and flags264.
Complete routine SHA-256:
`9bf493acfec755607cdbcc33485ef36ac027d6659ec22b2d8f8f536bf745356d`.
The entry saves ESI and ends with POP ESI/plain RET. No arguments are read.
Treat it as a void cdecl-compatible initializer; incidental EAX is not an integer
success contract. Its table reference, CRT allocator/error callees and stream
layout identify runtime infrastructure rather than game code.

- At `0x0064BF70`, zero stream count becomes 512; other signed values below 20
  become20. This is initially virtual zero-fill, not bytes read beyond a section.
- Call `_calloc(count,4)` at `0x004692C0`, storing the result at `0x0064AF68`.
  If null, force count 20 and call `_calloc(20,4)` again. A second failure calls
  `__amsg_exit(26)` at `0x00469AF0`. The ordinary error path terminates; no invented
  success return or guard is added if a test were to make that dependency return.
- Fill exactly the first 20 pointers with successive32-byte records beginning at
  `0x004BB170`, regardless of the larger allocated count. The remaining pointers
  retain calloc zero-fill. This independently corroborates the 32-byte original
  FILE layout; it does not establish modern CRT FILE compatibility.
- For descriptors0..2, consult the low-level8-byte descriptor records reached
  through `0x0064AE60`. A handle of zero or minus one changes the corresponding
  stream's DWORD at offset16 to minus one. Other handles retain its initialized
  descriptor value. Low-level `__ioinit` runs earlier and owns those records.

The static first three FILE records have descriptor DWORDs0/1/2 at offset16.
The pointer and count globals are initially virtual zero-fill. This routine does
not initialize the Win32 process heap or allocate the low-level handle pages.
It must not be confused with `__ioinit` at RVA 0x6EF10.

## Floating dispatch initializer, RVA 0x69570

New semantic name: `Crt_InitFloatingDispatch`; original symbol spelling unknown.
FPO `(56,0,0,0)`, complete SHA-256
`62053d22744bcb39cbdef764d3e4cc024e67ee2430ab627806a245af5277812a`.
No arguments, calls, stack storage or saved-register modifications; plain RET.
It stores six absolute function pointers:

| Destination VA | Helper VA |
|---|---|
| `0x004BBC2C` | `0x0046BCE0` |
| `0x004BBC30` | `0x0046BD60` |
| `0x004BBC34` | `0x0046BC70` |
| `0x004BBC38` | `0x0046BD40` |
| `0x004BBC28` | `0x0046C100` |
| `0x004BBC3C` | `0x0046C100` |

The last two writes share the helper address left in EAX. These are relocated
runtime code pointers, not new game globals or import slots. Local HIGHLOW
entries authenticate all eleven absolute pointer operands in this56-byte body,
as well as both non-null initializer table slots and the optional floating pointer.
No behavior claim
is made for the six uninspected helpers.

Its caller `__fpmath` at `0x00469540` is 23 bytes, SHA-256
`0ac1c6083a5742c6dd2fc01779c7502b0842d5d58f6f9e93277f9df9087af5f2`.
It calls this dispatch initializer, calls `__ms_p5_mp_test_fdiv` at `0x0046BC40`,
stores EAX at `0x004BB09C`, calls `__setdefaultprecision` at `0x0046BBD0`, then
executes FNCLEX and returns. Despite an earlier decompiler parameter guess,
__fpmath's FPO and body read no stack argument. The 19-byte precision helper calls
`__controlfp(0x10000,0x30000)` at `0x00471360`; these are CRT API encodings for the
precision selection, not literal raw x87 control-word bits. Native preservation
of this setup across the real rebuilt startup remains to be tested.

## Tracking and remaining executable work

Only the two newly identified routines at RVAs 0x6A6A0 and 0x69570 are promoted from
unidentified to analyzed/classification CRT. No production implementation,
compilation match, emulation result or native result is added for them. Existing
named CRT records used as context retain their stages. The platform module is
preflight boundary context; these routines have no game source ownership.

Linker version4.20, NB10 path `d:\projects\ignition\Ign_win.pdb`, Microsoft-style
SEH and Ghidra's Visual Studio1998 library signatures support a Microsoft CRT/ABI
family. They do not uniquely establish the game compiler or its flags. GCC/Clang/
LLD remain provisional behavior-validation tools. The runtime functions are
excluded from custom game C reconstruction under the existing CRT policy.

Before a playable executable is accepted: choose and document the compatible
runtime/startup bridge, wire the verified game constructor, preserve required
floating-point initialization, and validate native file/log/resource operations
using that runtime. Compare native startup state before WinMain. Then exercise
actual menu/frame/render/input/audio paths and representative races. The focused
DLL contracts and this static analysis do not satisfy those acceptance items.


## Isolated analysis completion

Analysis-only workflow, fidelity audit and export/check pass at snapshot
`ac3acea53e258c158feb86871e9198d1711e844fa7f2a9e6f267bb8985752fca`.
Affected RVAs are 0x69570 and 0x6A6A0, both analyzed/classification CRT with no
compilation, emulation or native result. The unchanged327-routine baseline was
actually renewed in this checkout, with 54 bounded native records. Its first run
failed the native keyboard foreground prerequisite and was not accepted; the
subsequent full run passed, including the actual native buffered-key probe.
That logistical renewal does not provide execution evidence for these two CRT
initializers. The staged policy gate and tracked hooks apply to the commit.


## Primary integration

The analysis from `b0e0565` is integrated with the newer triangle feature
`0545724` by explicit updates of only the two analyzed CRT records. The current
328 reconstructed records and their actual primary artifacts/results are retained;
no older database or isolated result artifacts replace them. Analysis-only
workflow, fidelity audit and export/check pass at snapshot
`9fcb1ec9591d035960e0d56c6a2681078021e9cb137b3b9dad95fdb962a7071d`, with 328 current compilation/emulation
records and 54 bounded native records. Neither CRT initializer has an execution
result. This bookkeeping does not establish native game acceptance.
