# Windows perspective triangle phases and command wrapper

> Byte-matching depth/phase update (2026-11-06): [current x87 source recovery](windows_lisa_vc42_depth_blend.md) preserves the original spill and live-register boundaries. The full LISA unit is still blocked by its precision guard; older component results below are historical and do not certify this source.

> Byte-matching update (2026-11-06): the current [VC4.2 foundation recovery](windows_lisa_vc42_foundations.md) uses documented x87 instruction blocks for the affected calculations. The complete LISA unit remains blocked by its retained precision guard. Modern-compiler execution results below are historical and do not validate the current source or establish byte matches.

Target: authentic `Ignition/Ignition/IGN_WIN.EXE`, image base `0x400000`,
SHA256 `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
The active Ghidra program remains the user-provided authentic-target assumption,
not an automated identity certification. Fresh bounded inspection found
`FUN_00451470` at the correct parent address; its guessed stdcall signature
is not ABI proof. No wrapper function was defined at `0x4516F0`; current local
PE bytes, FPO, complete control flow and callers establish that routine.
Raw decompiler output remains disposable and is not committed.

| Reconstruction | RVA / VA | Code bytes / instructions | Exclusive end | SHA256 |
| --- | --- | ---: | --- | --- |
| `Lisa_DrawPerspectiveTrianglePhases` | `0x51470` / `0x451470` | 629 / 143 | `0x4516E5` | `a5f7e68bfcfb22157ed2ab0fd8f3b6ac80b8a81d4465ed05e7da6cbb5e9b6f01` |
| `Lisa_DrawRasterPerspectiveTriangle` | `0x516F0` / `0x4516F0` | 64 / 14 | `0x451730` | `055c0925a29006fab41283b09bd9d16828a428410124c1ad1a1e38787b37e3f1` |

FPO tuples `(629,1,0,779)` and `(64,0,1,0)` agree with the parent four-byte
local reservation/three saved registers and the wrapper one stack argument.
The separate11-byte gap is not counted as either function. The parent RET is
at VA `0x4516E4`; its only calls are the actual row at `0x4537DC`, from
`0x45157B` and `0x4516D9`. The wrapper calls sorter `0x4512E0` at `0x45171E`,
then gradient `0x450F90` at `0x451726`, then JMPs to parent `0x451470` at
`0x45172B`. All instructions are reachable; no other calls/indirect edges occur.

## Interfaces, layout and original behavior

The parent takes no stack arguments. EBX/ESI/EDI are saved/restored; EBP is
untouched. The wrapper takes one stack packet pointer and returns through the
parent tail jump with caller cleanup. DEV-007 uses normal C89 calls, preserving
the externally relevant stack/register contract without claiming instruction
or incidental scratch-register/flags equality. Original source filenames remain
unknown; `decomp/src/lisa3d.c` is the existing reconstruction owner.

The wrapper always publishes flags zero. Only opcode21 publishes flags one
and reads the lookup DWORD at packet+68. It then reads the texture pointer
word at+4, runs the real sorter and gradient and enters the real parent.
The ordinary packet remains68 bytes. A72-byte composited extension exposes
the extra word without making opcode20 read it; the old lookup pointer stays
unchanged for other opcodes. Original all-equal-Y sorter prefix reads remain.

The parent owns only the two clip-working DWORDs at VA `0x63B578/57C`,
immediately before the existing sorted work. It reuses all existing
edge/gradient/current/short-edge/row/texture storage. The short-edge word at
`0x4B6378` is independently identified as copied Y8.8; it remains unread by
the row body. Size/offset assertions check the8-byte clip record,72-byte packet,
four-byte float-word views,52-byte gradient and16-byte lower-gradient layout.

Initial top/bottom differences are published before signed clamping. The upper
phase preserves the first fractional-row bias, conditional endpoint decrement,
ordered scale/edge publications and real row call. It reloads mutable shared
clip/length fields after that call. The lower phase installs the real lower
coefficients, preserves intermediate short-Y stores, clips its start/count,
copies middle-vertex fields and calls the same row. The aligned flat-bottom
case still calls the lower phase with zero lower Y length: its original
`lower_rows` uses `(lastY>>8)-((middleY-1)>>8)`, so that endpoint is included.
No guessed flat-triangle shortcut or per-pixel replacement renderer is used.

Original MOV copies from lower float cells use their raw32-bit representation.
Same-backing `real`/`bits` union views retain signaling NaN payloads, signed zero
and store widths; no duplicate float state is introduced. Extended volatile
private temporaries preserve the original multiplication/spill boundaries.
The parent uses caller precision before its first row; a returning row resets
to PC64 before subsequent phase setup. With no row calls it retains caller
control. Tests cover both paths rather than assuming an unconditional reset.

## Correct x87-only initializer query

The native no-row cases exposed an error in the earlier CRT adapter: modern
MSVCRT `_control87(0,0)` can mix differing SSE rounding bits into its return,
while original FNSTCW saves only x87. With x87 CW037F and MXCSR3F80, this made
the reconstructed saved word077F. Real row entry had hidden the mismatch by
overwriting that cell; the parent no-row case makes it observable.

Initializer `0x53C33` now obtains x87 independently using the real UCRT
`__control87_2(0,0,&x87,NULL)` API, whose installed32-bit declaration/export
were inspected. Existing MSVCRT precision selection/restoration remains.
Whole-Lisa validation DLLs link six real MSVCRT functions plus that UCRT query,
through a combined import archive; no successful fake query is used in native
execution. Emulation models only this exact zero-mask, x87-output-only query.
Unrelated generic paths retain explicit nonreturning API boundaries.

The constructor checkpoint also authenticates its149-byte body, including
all87 ordered public writes. The previous reconstruction skipped intermediate
scratch publications while producing the correct final arrays. It now retains
scratch15, loop index and divisor publications, original integer conversions,
the final zero and4096 publications, and table/scale store order. Every root
compares immediate constructor state, restored x87 control and empty tags
before the parent can overwrite anything; native additionally checks unchanged
SSE control. The267 roots produce23,229 matched constructor publication events.

This adds a modern UCRT dependency to the provisional validation binding; it
does not establish the original compiler or a Windows95-compatible final build.
DEV-008 still has the separate row-reset limitation: `_fpreset` additionally
resets MXCSR/private CRT state. Native checks measure original-preserved3F80
versus rebuilt1F80 when rows execute, and require3F80 preservation on both
sides when none execute. Correcting the reconstruction's saved-word error is
not a gameplay change or an original-bug fix requiring a compatibility toggle.

## Validation contract

`uv run tools/verify_lisa_perspective_parents.py --record` directly compiles
the complete C89 Lisa module and binds the actual sorter, gradient, row and
table initializer. The contract covers145 parent roots and122 wrapper roots,
7/19 access faults,2,298,235 ordered arena/publication/child-entry events,
432 row entries, all584 selected state bytes and the whole1MiB arena.
It includes zero through four row calls, with three/four arising from actual
same-thread consecutive wrapper invocations, without resetting shared state,
frame/texture contents or floating environment between the two triangles.

Fixtures cover permutations, fractional and clipped starts, flat top/bottom,
degenerate/all-equal-Y and zero depth,320x200/640x480 geometry, signed zero,
infinity/signaling/quiet NaN bit copies and all12 canonical masked x87 modes.
No-row cases separately test each mode while SSE rounding differs. Guarded
packet cases prove opcode20's68-byte boundary and opcode21-only lookup read;
frame, texture and lookup faults compare public prefixes. Input-state reads
are captured diagnostically but their order is not an equality claim.

Native Windows maps an ordinary disposable PE copy with actual HIGHLOW
relocations, forces rebuilt-DLL relocation and runs owned worker contexts.
Four hardware execution breakpoints observe sorter, gradient, phases and row
entries; no instruction is patched or hand assembly emitted. Stack/nonvolatile
registers, zero/one/two-phase paths, final canonical x87 control/tags, reset
status when rows ran, and the measured MXCSR distinction are checked.

Masked exceptions and initially empty x87 stack are the supported entry scope.
Reserved control encodings, pending/unmasked trap timing, private fault
GPR/flags/FP-stack/stack equality, arbitrary aliases into module state and
concurrency remain unverified. Native full-game startup, menus, presentation,
input, audio and representative races remain open. The threaded dispatcher
and its bridges, then actual scene/frame orchestration, are the next work.
