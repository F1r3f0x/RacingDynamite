# Windows Lisa scene lifecycle reconstruction

The [current C startup review](../ports/menu-engine-setup.md) supersedes
earlier implementation and verification status here. Original observations
and historical code comparisons below are retained.

Target: authentic standard `IGN_WIN.EXE`,915,968 bytes, image base0x00400000,
SHA-256 `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Addresses below are preferred VAs unless labeled RVA. Local PE/FPO/instruction
and initialized-data checks are independent of inherited DOS source/Ghidra names.
Ghidra MCP inspection uses the user's active-authentic-target assumption.

| Routine | RVA | Bytes | FPO tuple | Complete SHA-256 |
|---|---|---|---|---|
| Lisa_InitEngineMemory |0x468D0|863|(863,1,0,5127)|b2b00c07121c2130d597a4d73277fb61a693a79b5d86d5a467b5a32dbcd7e73b|
| Lisa_FreeEngineMemory |0x46C30|104|(104,0,0,521)|af9b2e35aeac64dfed46aadf385099bd8e2008e2f0154901e84aa86d628f3fbc|
| Lisa_InitSpatialGrid |0x46CA0|230|(230,0,3,5142)|ca772f7e95767b59526b76066e1ad804e0f8a502188f6cf13e0ecbd043e61618|
| Lisa_PrintVersion |0x5B4F0|34|(34,0,0,0)|719ae03224b3f4a4ab08fa52985cd65454730bd8de870f8afe632d9216951802|

All use ordinary caller-cleaned cdecl-compatible entry/return. Initializer takes
no arguments and returns its168-byte camera allocation or null. Cleanup takes no
arguments and has no semantic return value. Spatial setup takes width/height and
32-bit object count and returns0/-1. The banner retains its verified two printf
calls, strings and zero return. Original Windows translation-unit filename is
unknown. Modern GCC16.2/LLD are provisional behavioral validation tools, not an
identified original compiler.

## Ownership and actual prerequisites

The existing lisa module is migrated directly in place. Superseded DOS bodies
and header declarations are removed rather than copied into an archive. Its
verified banner is retained. The graphics selector/lifecycle glue remains an
explicit separate extracted boundary; the banner is no longer extracted there.
The shared builder, focused builder and future native builder use one actual
`compile_lisa` compilation contract. No fake engine success routine is introduced.

Menu initialization RVA0x29A0 calls the engine allocator and spatial setup;
menu cleanup0x38F0 calls engine cleanup. These menu roots and the full frame loop
are still unreconstructed. Current Windows menu presentation uses camera zoom
at0x30 and screen center X at0x9C; its public field spelling is corrected without
changing the verified offset, under the existing Menu_InitDisplayMode0x3B10.

## Independently recovered state

The camera is published at0x0063C5F0. The separate0x0063C5C8 global holds texture
sheet pointers, not the camera. A local instruction/data-flow check corroborates
this distinction. The168-byte camera contains position/rotation doubles, zoom,
render options, runtime state and projection values. Projection values at0x80/
0x84 scale horizontal/vertical projection;0x88 is added as a depth bias in the
transform consumer. They are not the old header's viewport X/Y/width fields.
Four settings at0x8C..0x98 and the runtime-state area's full meanings
remain opaque. Their offsets, default values and bytes are recovered without
inventing names for those meanings. Original packing4 versus8 cannot be uniquely
distinguished here; reconstruction asserts exact sizes/offsets independently.
The spatial object's42-byte payload is opaque until its real consumers migrate.

The owned-allocation list/count at0x0063C5D0/0x0063C5D4 tracks nine engine buffers
and appended spatial allocations. The500 records beginning0x0063B610 are a
separate memory-touch table;0x0063C5B0 counts DWORDs, two per record. The actual
RenderScene consumer0x466D0 samples bytes in each record's base/span using rand
while the iteration at0x0049C9BC is active. The three initializer spans are6800,
4000 and10800, not allocation sizes. Names based solely on DOS guesses are not
used for them. The auxiliary cleanup-reset scalar at0x0049C9AC is still only
classified by its reset behavior.

Initializer calloc requests are(5000,4),(1500,4),(3000,4),(6200,4),(1,168),
(20000,12),(14000,8),(1000,4),(150000,4),(8100,4). It explicitly clears6000 depth
heads and stores nine owned pointers. The allocation-list and depth-head failures
can fault before a graceful return; the visible-submesh allocation is not checked
by the final success conditions. Those behaviors are preserved. No failure guard,
cleanup-on-failure or bug fix is added. Cleanup reloads live list/count after a
non-null free and deliberately leaves other published pointers dangling.

Spatial setup computes signed truncating division of wrapped width/height plus255
by256, allocates grid cells, free-object pointers and42-byte records, appends all
three ownership entries even on failure, then conditionally fills free pointers
and a minus-one sentinel. It keeps original wrapping and failure publication.

## Sine computation and compiler findings

The8100 float samples cover integer angles-1800 through6299. Original constants
at0x0047ADC0/0x0047ADC8 are exactly0.1 and0.017453292519943334. FSIN executes at
0x00446C0A after the two original x87 multiplications. The cosine backing is the
same allocation plus900 float elements. Actual native table equality is checked
in12 masked precision/rounding modes.

The C89 source uses standard sin, compiled to FSIN without handwritten assembly.
A real compiler probe found unsafe constant folding of the first sample unless
`-frounding-math` is present. Shared/direct compilation also prohibits association
and reciprocal transforms and retains excess precision. The contract checks that
compiled code contains FSIN. This does not identify original compiler flags or
prove arbitrary unmasked/FPSW/nonempty-stack behavior.

## Actual validation and limits

The direct complete-module contract currently passes175 initializer,186 cleanup,
38 spatial-grid and one banner root comparisons, including12 masked precision/
rounding modes, each single allocator failure and paired persistent cleanup/grid
sequences, reinitialization without cleanup, live free-boundary count mutations
and full/near-full memory-touch tables. Independent camera defaults and original
allocation argument sequences are asserted. CRT allocation/free/printf boundaries are explicitly controlled.
Return values on normal returns, ordinary saved registers/cdecl stack, FPCW,
empty x87 stack, globals, requested heap bytes and API-boundary snapshots are
compared. Null-failure faults compare their address/access and state/call prefix;
incidental fault-register equality is not claimed. These are recorded root
coverage figures. Full inventory renewal subsequently passes for331 reconstructed
routines with57 bounded native records.

Actual whole-module compilation and shared DLL linking pass. Thirteen tracking
guards pass after adding Lisa/math transitive build inputs. Menu regression passes
1,958 suite comparisons; the corrected per-routine counter records6 actual root
comparisons for Menu_InitDisplayMode, rather than attaching the suite count to
that function. All original comparison assertions remain active.

## Actual native execution

`uv run tools/verify_lisa_lifecycle_native.py --record` builds a C89 child host
and production DLL. The runtime copy of the original is HIGHLOW-relocated to
0x30000000 and its Kernel32 imports are resolved. The DLL's preferred base is
reserved, forcing real loader relocation. Original CRT heap initialization at
RVA0x6AE90 (57 bytes, SHA-256
`ec42e04c57c285cd1ae4151b7ef75542b5b59db625e5ad61310456c77dfd3706`)
executes before the original routines; it calls HeapCreate and the real original
small-block allocator initializer. Original calloc/free execute unchanged.
The rebuilt module uses actual system msvcrt allocation/free, not fixture APIs.

Actual native checks pass36 initializer pairs,36 spatial pairs and72 cleanup
pairs. Each of12 masked x87 modes exercises zero,11 and1500 objects, with world
sizes0,2000 and51200. Camera168 bytes and all8100 sine floats compare exactly.
Zeroed requested allocation ranges, the nine/twelve-entry ownership list, typed
memory-touch records, draw/cosine aliases,42-byte object stride, free sentinel and
retained cleanup state are checked. Different allocation addresses are compared
by their independently verified graph identities; there is no broad numeric mask
or assertion that allocator internals are identical. Both real CRTs accept the
zero-sized allocations on this host. Native induced allocation failures are not
claimed; failure/fault and free-boundary mutation cases remain explicit emulation.

The native probe excludes banner/CRT stdio and does not execute the full original
CRT entry, scene renderer, menu/frame, game input/audio or races. It checks CRT
control-mode preservation, not GPR/FPSW/nonempty-stack equality, unmasked FP
exceptions, arbitrary faults/reentry or concurrency. No original asset or binary
is modified; all runtime copies are under build/runtime. This is bounded scene
storage validation, not a playable rebuilt game.

## Commands and completion boundary

- `uv run tools/verify_lisa_lifecycle.py --record`: actual direct complete-module
  compile/link and controlled-CRT differential execution, with per-routine counts.
- `uv run tools/verify_lisa_lifecycle_native.py --record`: actual native phase above.
- `uv run --with pefile==2024.8.26 --with capstone==5.0.7 --with unicorn==2.1.4 python tools/build_decomp.py`:
  complete shared focused DLL build; still not a playable executable.
- `uv run python -m unittest discover -s tests -p test_windows_tracking.py`:
  applicable transitive freshness guards. Existing ownership tests also apply.

Both actual verifiers are registered with record=True in the full verifier.
Full inventory renewal, fidelity audit and export/check pass. Final snapshot is
recorded in the active plan; staged gates and tracked hooks apply to the commit.
The banner raw-byte comparison is different under the provisional compiler.
Source fidelity labels describe the reconstructed behavior;
no instruction equality, exact original compiler/flags/packing directive or
whole-game runtime parity is established by those labels.
