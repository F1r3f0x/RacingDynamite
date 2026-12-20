# Windows CRT executable entry reconstruction

Owner: crt_startup; game WinMain remains platform-owned. Original source
filename and translation-unit boundaries are unknown. Authenticated target
SHA-256 7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
New entry RVA 69950; existing precision helper RVA 6bbd0 remains protected.

## Complete original extent and SEH ownership

The PE AddressOfEntryPoint is 69950. Its SEH prologue reads FS:[0], installs
handler 46f11c and scope table 47afe0, saves EBP and exception-stack state.
The scope table has exactly the observed row (-1, filter 469aa3, handler 469abe).
Filter 469aa3..469abd is independently recorded by the original FPO inventory
as a 27-byte nested routine. The handler begins 469abe, resets ESP from EBP-18,
forwards the saved exception code to quick exit 469800, and falls through the
common epilogue. The normal exit path includes JMP 469aa1 -> 469aca. Epilogue
469aca..469ae3 removes the call argument, marks scope level -1, restores FS:[0],
registers, EBP and returns. INT3 alignment begins at 469ae4; next known routine
starts at 469af0. The complete contiguous entry/SEH emission is therefore
69950+194 (404 bytes), including the nested 27-byte filter. The existing filter
candidate is retained and the inventory reports this explicit overlap once.

Ghidra's 334-byte body is not used as the comparison extent: it excludes
ADD ESP,4 at 4699fe, JMP at 469aa1 and the filter/handler/epilogue following the
non-returning exit call. These emitted instructions are retained in full;
no dead-code trimming or guessed range gaps are used. Direct full-image
instruction decoding, PE entry identity, scope targets, frame restoration and
independent filter FPO evidence establish the boundary. Complete extent SHA-256:
7d3820d377c1dd3e7c94960997b3e74d5f3ec858105e2dc075fb8fbbc7b4811d.

## Original behavior

GetVersion populates original OS-version DWORDs at 4bb0bc/c0/c4/c8. Heap
initialization runs before scope level zero; failure passes 1c to 469af0.
Inside __try, IO and multibyte initialization precede command/environment
capture, argv/envp construction and constructor-table execution. NULL command
or environment calls normal exit(-1). Quoted executable-name scanning honors
original multibyte lead-byte handling; unquoted scanning stops at byte <=20.
Leading argument whitespace is skipped. Startup info is not wholesale zeroed:
only dwFlags is cleared before GetStartupInfoA. Show mode defaults to 10 or
uses low WORD wShowWindow when STARTF_USESHOWWINDOW is set. WinMain receives
current module, NULL previous instance, remaining command tail and show mode;
its return value goes to normal exit. The exception filter passes exception
code/information to original 46e1f0 and handler calls quick exit.

Original CRT callees remain separately inventoried dependencies, not stubs.
Full production link, CRT/non-code scope metadata placement and native startup
certification are unfinished. Object matching is not executable equality.


## Original constructor and floating-point dispatch

Additional crt_startup-owned RVAs: 69540 (_fpmath,23), 69570 (floating dispatch,56),
697b0 (_cinit,48), 698f0 (_initterm,32), 6bc40 (processor-feature dispatch,41).
_cinit captures optional callback at 4bb0a0 once; its original file value is
469540 (_fpmath). That callback initializes six floating dispatch cells, stores
the Pentium FDIV probe result at 4bb09c, calls default precision and executes
FNCLEX. The one FNCLEX instruction is an explicit assembly exception: the vintage
C interface cannot express that exact x87 status operation without a helper call.
No instruction bytes or opaque assembly blob are used; original control/status
behavior and full function comparison remain required.

Six dispatch cells 4bbc28/2c/30/34/38/3c are initially 471530 (original uninitialized
floating runtime handler, separately unreconstructed). The initializer assigns
46c100,46bce0,46bd60,46bc70,46bd40,46c100 respectively. These are actual original
MOV operands, not guessed numeric callbacks or replacement stub implementations.

The feature helper requests module literal KERNEL32 at 47b024, then export
IsProcessorFeaturePresent at 47b008 and calls its stdcall DWORD-argument signature
with feature zero. Missing module/export takes original fallback 46bbf0.
The runtime feature probe/fallback implementations remain separate dependencies.

Original six constructor table DWORDs at 47c000..47c017 are
0,402970,0,0,46a6a0,0. _cinit first calls _initterm(47c00c,47c014), then
_initterm(47c000,47c008). Thus original C initialization invokes stream-table
setup 46a6a0, and C++ initialization invokes Menu_InitModelDataThunk 402970.
Precision runs through the optional _fpmath callback before both tables; the
provisional precision-only .CRT$XCT registration is superseded by these actual
source table records. Standard ordered XI/XC section suffixes express their
semantic begin/entry/end roles; original linker sorting/placement remains to be
recovered and certified. No startup registration is silently dropped.


## Focused code generation and remaining entry difference

The complete startup TU now matches all 23 bytes of _fpmath, 56 of floating
initialization, 48 of _cinit, 32 of _initterm and 41 of the processor-feature
helper. The established 19-byte default-precision helper remains matched.
The initial exception-code local collided with EXCPT.H's exception_code macro;
the local was renamed, leaving the pinned SDK header unchanged.

The entry progressed from 412 to 407 to 404 emitted bytes. Capturing the actual
environment return without an extra volatile reload, explicit unquoted/quoted
control flow, and keeping the show-mode expression at the WinMain call recover
the original instruction/branch and frame geometry. Direct byte-expression
caching avoids an extra named-local spill. No flags or comparison code changed.
The remaining sole difference is byte offset e0: original MOV BL,[EBP-28] versus
emitted MOV BL,[EBP-2c]. Both instructions immediately precede MOV BL,[ESI],
but the difference is not ignored. Lifetime, local type, version-global and
register-local trials did not resolve it and were discarded. The complete
entry is different and unfinished, including this compiler-generated temporary.

Four named source assertions fix the 32-bit callback pointer, 68-byte
STARTUPINFOA and original dwFlags/wShowWindow offsets 44/48. This supersedes
DEV-018's provisional startup-registration bridge; old behavioral receipts
are not reused as byte evidence. Downstream CRT runtime and final native
initialization remain unfinished dependencies, even where wrappers match.

## Exception and non-code bindings

The compiler emits one complete 404-byte _CRT_Entry code COMDAT, including its
nested filter and handler; no per-label slicing or range truncation is used.
The generated 12-byte scope object resolves its actual local COFF code labels
to (-1,469aa3,469abe), exactly agreeing with the authenticated table at 47afe0.
The current compiler data symbol is $T25620. Its label offsets are independently
resolved from the parent code section, not guessed from symbol spelling.

__except_list is an unresolved compiler/linker symbol whose original FS-segment
operand value is zero at all three entry accesses. The matching.json va=0 entry
is this authenticated segment-relative offset, not an image data VA or a fake
C object at NULL. Production linking must supply the original absolute symbol.
No exception-chain memory backing is invented.

A separate complete-object check resolves actual DIR32 fields and verifies all
64 bytes of 14 typed non-executable records: the six constructor table words,
optional FP callback, six initial floating dispatch pointers and scope row.
Results are retained in build/crt-entry-initializers-check.json. Both complete
feature literals including NUL are also checked against authenticated bytes.
These checks establish scoped initializer agreement, not final section ordering,
non-code metadata completeness, reproducible linking or executable equality.

The new operand correspondences below come from original instructions, data,
compiler definitions and the independently authenticated import recipe. The
existing _WinMain@16/_exit mappings remain unchanged. Source definitions now
establish __cinit and the other recovered C runtime identities.

| COFF symbol | Original resolved operand |
| --- | --- |
| `_g_crtStartupOsVersion` | `0x4bb0bc` |
| `_g_crtStartupWinVersion` | `0x4bb0c0` |
| `_g_crtStartupMajorVersion` | `0x4bb0c4` |
| `_g_crtStartupMinorVersion` | `0x4bb0c8` |
| `_g_crtStartupEnvironment` | `0x4bb150` |
| `_g_crtStartupCommandLine` | `0x64bf74` |
| `__ioinit` | `0x46ef10` |
| `___initmbctable` | `0x46ef00` |
| `___crtGetEnvironmentStringsA` | `0x46eaa0` |
| `__setargv` | `0x46e620` |
| `__setenvp` | `0x46e530` |
| `__ismbblead` | `0x46e480` |
| `__amsg_exit` | `0x469af0` |
| `_Crt_FilterStartupException` | `0x46e1f0` |
| `__exit` | `0x469800` |
| `__except_handler3` | `0x46f11c` |
| `__imp__GetVersion@0` | `0x64c334` |
| `__imp__GetCommandLineA@0` | `0x64c330` |
| `__imp__GetStartupInfoA@4` | `0x64c32c` |
| `__imp__GetModuleHandleA@4` | `0x64c328` |
| `_g_startupPrecisionInitializer` | `0x4bb0a0` |
| `_g_crtStartupFdivFeature` | `0x4bb09c` |
| `_g_crtFloatingMain` | `0x4bbc28` |
| `_g_crtFloatingA` | `0x4bbc2c` |
| `_g_crtFloatingB` | `0x4bbc30` |
| `_g_crtFloatingC` | `0x4bbc34` |
| `_g_crtFloatingD` | `0x4bbc38` |
| `_g_crtFloatingLast` | `0x4bbc3c` |
| `_g_crtCppInitializersBegin` | `0x47c000` |
| `_g_startupMenuInitializer` | `0x47c004` |
| `_g_crtCppInitializersEnd` | `0x47c008` |
| `_g_crtCInitializersBegin` | `0x47c00c` |
| `_g_crtStreamInitializer` | `0x47c010` |
| `_g_crtCInitializersEnd` | `0x47c014` |
| `_Crt_TrimTrailingFractionZeros` | `0x46bce0` |
| `_Crt_ParseFloatOrDoubleBits` | `0x46bd60` |
| `_Crt_InsertDecimalSeparator` | `0x46bc70` |
| `_Crt_IsDoubleNonNegativeOrUnordered` | `0x46bd40` |
| `_Crt_DispatchFloatFormat` | `0x46c100` |
| `_Crt_UninitializedFloatingEntry` | `0x471530` |
| `__ms_p5_test_fdiv` | `0x46bbf0` |
| `__imp__GetProcAddress@8` | `0x64c370` |
| `??_C@_08OBID@KERNEL32?$AA@` | `0x47b024` |
| `??_C@_0BK@JEGK@IsProcessorFeaturePresent?$AA@` | `0x47b008` |
| `__except_list` | `0x0` (FS segment offset) |
| `$T25620` | `0x47afe0` |

## Caller evidence and limits

get_program_info authenticates the image before current entry and initializer
queries. Ghidra defines entry, _cinit, _initterm, _fpmath, floating dispatch and
feature helper; its entry reachability omits emitted non-returning-call tails
as detailed above. Direct scans of inventoried complete extents retain actual
argument/cleanup windows in build/crt-entry-callers.json. Constructor and SEH
callback addresses additionally come from their original data records. Scans
are not a claim about absence of indirect or uninventoried callers.

- _fpmath: 0 direct sites.
- Crt_InitFloatingDispatch: 1 direct sites; 0x469540 _fpmath.
- _cinit: 1 direct sites; 0x469a0b CRT_Entry.
- _initterm: 4 direct sites; 0x4697c5 _cinit, 0x4697d7 _cinit, 0x4698b0 doexit.
- CRT_Entry: 0 direct sites.
- __setdefaultprecision: 2 direct sites; 0x46954f _fpmath, 0x471389 _fpreset.
- _ms_p5_mp_test_fdiv: 1 direct sites; 0x469545 _fpmath.

The later stack-probe batch's complete-TU rebuild renumbers the scope object
from $T25590 to $T25595. Both native-target fields are independently resolved
from actual parent COFF labels and the complete12-byte initializer still equals
(-1,469aa3,469abe) at47afe0. The old binding is replaced after that check; no
entry instructions, data layout or comparison rules are changed.

The floating-text callback batch corrects three address-only declarations to their
parameterized signatures, explicitly casting only when storing generic initializer
pointers. The complete-unit compiler renumbers the scope object to $T25602. Its
actual local label relocations are independently resolved and all12 bytes still
equal the same authenticated row; this replaces $T25595 without changing any
entry instruction or original layout.

The later BD40/BD60 callback signature recovery in windows_crt_float_dispatch_tail_matching.md
renames that same scope to $T25606 from $T25602. Its complete12-byte initializer
and original handler targets are independently rechecked; the404-byte entry body
and six stored callback initializer values remain protected. Historical scope
binding artifacts are preserved rather than overwritten.


The FP linkage reconstruction renumbers this unchanged scope to $T25620 from
$T25606. The complete owner code remains404 bytes and its existing one-byte
stack-cache difference is unchanged. Actual local code labels at offsets339/366
resolve the complete12-byte initializer to FFFFFFFF/469AA3/469ABE at47AFE0 before
rebinding. See windows_crt_fp_linkage_matching.md and its fresh record audit.

## Complete native-frame follow-up after3b30fc0

A documented complete symbolic SEH/frame exception preserves the dead EBP-40
read and produces all404 original bytes. The compiler-generated scope is replaced
by the same semantic12-byte record in the existing exception owner. Code-address
addends339/366 and every old initializer are checked independently; no shared
layout assertion, range or comparison is removed. See
windows_crt_entry_native_frame_matching.md and tools/startup_scope.py.
