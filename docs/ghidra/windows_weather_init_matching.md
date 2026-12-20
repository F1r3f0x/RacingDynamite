# Windows weather initializer: RVA 0x1CEA0

The authenticated Windows image SHA256 is
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
`Race_InitWeather`, called at VA41CE0E by scenery initialization, owns the complete
740-byte FPO extent VA41CEA0..41D184. Its SHA256 is
`95299fc76be86c2405f70a5c75eaa05ef9d5a4d0e0f4f691d962e873b6ac760e`.
`build/weather-init-next-ghidra.json` retains program identity, instructions,
metadata, decompilation and caller evidence. Ghidra's body omits the three-byte
`ADD ESP,4` at VA41D03B after normal `exit`; the comparison retains all740 bytes.

`weather_init.c` is an independent reconstruction boundary; the historical
translation unit is unknown. The pinned complete unit produces a683-byte COMDAT,
so this routine remains **different**, not a relocation-aware match. No function
boundary, assertion or comparison is weakened. Existing complete units must retain
all runtime sections, initialized bytes, relocations and COMMON extents.

Track0 selects type1, track4 type2, track1 type3; three live track tests follow
a tick reset. The first original track load precedes the reset. The compiler
reschedules some nonaliasing reads; arbitrary aliasing, concurrency and such
read scheduling are not certified. Types1/2 allocate two40000-byte meshes, without
adding either to accounting and without mesh NULL guards. The first viewport uses
existing `g_pRainMesh_P2` VA563C34 despite that misleading name; later viewports
clear the other mesh VA563C30. Descriptor allocation is live count times288 with
DWORD wrap. Accounting re-reads count after allocation and updates even on NULL;
only descriptor NULL calls Mem_FatalOutOfMemory.

Each viewport creates nine32-byte LisaObjectDescriptor objects. Calls VA41CFDE
and41D013 have seven DWORD cdecl arguments: descriptor, mesh, auxiliary2, option200,
option0, radius1000, option0; caller cleanup28 confirms the existing typed ABI.
Only result-1 fails. A third viewport logs the unsupported-camera message and
calls normal exit1. Failure literal VA498FA8 is exactly
`Error while creating the weather` plus NUL (33bytes); unsupported literal
VA498F78 is `Error, does not support more than 2 cameras!!!\n` plus NUL (48bytes).
The source retains the common error path and hypothetical return from exit.

Every viewport reads the **first racer** at VA5DAFFC, converting doubleXYZ0/8/16
with the real CRT `_ftol` calls VA41D045/41D05C/41D074. There is no viewport stride.
The descriptor publication is reloaded after each conversion and for each parameter
store. Lisa_MoveDynamicObject at VA41D0AC receives the current descriptor; its result
is ignored. Raw state stores retain the observed interleaved ordering.

Calls VA41D145/41D169 to Race_PlaySpatialSound have nine DWORD arguments, cleanup36:
`(1,0,0,-1,0,0,0,0.0f,0.0f)` for type1 and sample2 for type3. The two live type tests
are independent; a callback changing1 to3 can cause both calls in one iteration.
Type2 retains existing voice handles. Type3 skips all mesh/descriptor/active/motion
initialization. All loops re-read the live signed viewport count.

## Canonical data ownership

`build/weather-init-bindings-next.json` records15 nonoverlapping actual COFF object
views. Existing race/menu/platform owners supply track552FC4, pool55307C,
accounting494980, racer pointer5DAFFC, active552F30[2], count54F98C, type553774 and
mesh pointer563C34. The initializer adds these seven COMMON definitions (52bytes),
wholly within the original loader-zero `.data` tail:

| Object | VA | Bytes |
| --- | --- | ---: |
| tick | 563CF4 | 4 |
| other mesh pointer | 563C30 | 4 |
| descriptor pointer | 553030 | 4 |
| raw words | 563D28 | 8 |
| raw words | 563D38 | 8 |
| raw motion words | 525E30 | 16 |
| voice handles, observed view | 525E50 | 8 |

These addresses follow original absolute operands, not source offset arithmetic.
The descriptor cell follows reset's553010[8] view; voices end at existing HUD
pointer525E58. The original type3 loop has no two-viewport guard: excessive count
can overwrite adjacent data. No clamp is added. That malformed-count adjacency and
final COMMON ordering remain unfinished production layout work. Ambiguous words
are not assigned speculative float meanings.

## Component evidence and limits

`build/weather-init-component/839a6a9d91c8451384e6b512e7c53632/result.json` and its
retained probe execute complete original/source weather bodies, actual existing
Lisa_CreateDynamicObject, Lisa_MoveDynamicObject and CRT `_ftol`, using actual
complete-TU COFF definitions/COMMON extents. Original create's VA446D93 operand
also authenticates the existing free-slot cursor VA63C5E8. The test covers139 pairs,
4369 checks,3294 real conversion calls,1108 real create calls,1098 real move calls,
80 modeled sound calls,18 terminal paths and18 fault pairs. It compares all bound
cells, full mapped fixture buffers/objects/grid, ordered call arguments, faults,
and normal stack/nonvolatile-register/control-word preservation, with separate
state assertions for coordinates, arguments, accounting, clearing and retained data.

Cases include negative/zero/one/two counts, third-camera termination, each NULL
allocation, real slot exhaustion, NULL racer, count mutation during allocation,
live type/count changes during sound, finite/nonfinite/overflow conversions and
masked53/64-bit x87 precision/rounding modes. LISA uses the existing slot stack
and grid; conversion is actual FISTP, including signed64 indefinite lowDWORD0.

Mem_Calloc, Mem_FatalOutOfMemory, Log_Printf, exit and Race_PlaySpatialSound are
explicitly modeled boundaries in this component. This is not actual heap/audio,
native fatal/exit behavior, arbitrary aliasing/concurrency/private state, enabled
floating exceptions, excessive type3 adjacency, complete linking, original layout,
whole-file equality or native game acceptance. The source routine remains different.
