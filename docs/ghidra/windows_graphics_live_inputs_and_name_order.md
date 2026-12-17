# Graphics live inputs and signed-name publication

See the [current behavioral C review](../ports/mesh-inputs.md) for mesh
loader implementation, ordering, reviewed cases and limitations. Older
byte comparisons and implementation status below are historical.

This batch improves two existing ordinary-C routines. Both complete original
extents remain `different`; it adds no matching function or C/C++ matching byte.
Historical source language and translation-unit boundaries remain unknown. The
selected C frontend, compiler flags, headers, layouts, mappings, data, runtime
policy and every existing assembly implementation remain unchanged.

| Routine | Owner | Original bytes | Selected C bytes |
| --- | --- | ---: | ---: |
| Gfx_MeshReadChunk, RVA 0x62540..0x63210 | graphics_mesh_reader.c | 3280 | 2844 |
| Gfx_BakeResourceLightmaps, RVA 0x63CD0..0x64B80 | graphics_resources.c | 3760 | 3262 |

Ends are exclusive. Extent gaps are not counts of differing instruction bytes.
The authenticated original image SHA256 remains
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.

## Signed names: existing real byte and index snapshots

The complete mesh parser has SHA256
`11b639e845aeec4f431c88f23d8de63efa0e3793b0af89ca6ec934d06decb199`;
its extent includes 3237 executable bytes, three alignment bytes, a 20-byte jump
table and 20 selector bytes. Existing identity-first Ghidra reads and every
returned memory span were independently checked against the original PE.
The wrapper calls it at VA 0x4624C2; its ten self-recursive call sites remain
original evidence, not a claim that the selected C reproduces that CFG.

The native name loops in cases 0x4000 and 0xA000 read one byte, load the old global
index, increment the global index, store the byte, publish its signed value and
test the cached value. The prior C publishes/reloads the value early, increments
after the byte store, tests the global again and adds an unobserved zero write.
The selected macro uses only a real signed-byte and old-index snapshot to express
the observed memory publication order. NUL and high-bit bytes remain unchanged;
no name capacity, guard, repair or new storage is introduced.

Actual H1 code recovers that memory order and removes the extra value reads and
trailing zero write. The separate unsigned byte-reader path at VA 0x462F8A retains
its raw code and relative relocation tuples. All five matching siblings, storage,
publics and sibling frames remain exact. Target frame locals/arguments/prologue
flags remain unchanged; its length word changes. Native has one local DWORD,
but full original FPO equality is still absent.

The selected complete source SHA256 is
`f3ea8b751703bf3c7e9870029e5157d723dfd154b3a659f528cbebdad7cb3f5d`,
terminal `build/reconstruction-experiments/run-46ebb6b6562642ccb8a1e2c98a5d9d65/terminal.json`.
The unchanged current-path control is run-0cb99faeb40249cba29d9bd33f22717a.
Three hypotheses used four canonical invocations including that control. H2
header/length and H3 separate-container proposals are not adopted: despite
recovering real lifetime/CFG facts, they spill the length and regress the frame.
The selected H1 keeps the earlier six-call grouped CFG and first actual mismatch
at +6. Its MOVSX/TEST scheduling still differs from native MOVSX/CMP placement;
full fault-register/flags/trace equality is not claimed.

Independent original/context evidence and all 112 unchanged-parser wrapper
exclusions live under `build/graphics-mesh-type-proposal/`. The terminal review is
`packet-review-after-three.json`, SHA256
`a87cd9ba9cea132f7fda30886083efb92f95f01a9530ce5d2f4f4b0f7c2daa0c`.
Foreign copied-header controls and wibo observations remain historical contexts;
none is substituted for the canonical owner or promoted to a match.

## Lightmaps: live binary32 inputs and x87 association

The complete lightmap baker has SHA256
`0d5b17fe02d31906e961826f3cc6bfb5c415a645255fefb95edbc975aef9da87`.
A new identity-first, discard-only Ghidra session retains 55 responses at
`build/graphics-lightmap-type-proposal/evidence/ghidra-original.json`, SHA256
`3d867acfbe3d14303277b41302e397d9699fac625d3c16b7b6a4f187f92bdc36`.
All 3760 bytes and 885 decoded instructions agree with the authenticated PE.
The evidence map binds the real caller, 52 call sites, local argument homes,
file-backed coefficients/control and loader-zero state; no capacity is inferred.

Native VA 0x464264..0x4642BA rereads nine global triangle binary32 fields after
normal/distance calls. Prior C instead uses older binary64 tri[] snapshots.
The selected centroid expressions use fresh global fields with double promotion
and the original associations X=(1+2)+0, Y=(0+1)+2 and Z=(1+2)+0. Native quad2
is explicitly copied even though it is write-only in the current C; all arrays
and all quad copies remain unchanged.

The first live-input candidate reassociated Z to (0+1)+2 under the pinned
compiler. That is a new regression and is not accepted. The selected H3 uses the
existing centroid.z accumulator to recover the native association. Actual code
has FLD m32, FADD m32, FADD m32, FMUL m32 and one final FSTP m64, without
intermediate rounding stores. Only three operand-addend bytes differ from H2.

Native also calls camera distance before reading view->scale44. Prior C reads
and spills scale before that call. The selected source receives distance into
the existing ratio, computes scale, then divides. Actual code keeps the distance
result in the x87 stack while loading scale after the call, stores scale to m64
and divides by it without an extra distance rounding spill. Constants, widths,
callee prototypes and all other source expressions remain unchanged.

The selected complete source SHA256 is
`deac4f7a14baaa3bc95cfc60cd42550108c5562a20318deace4aed3d398b7b5d`,
terminal `build/reconstruction-experiments/run-9cb4e672ecc54761879a1f659c941e65/terminal.json`.
The unchanged current-path control is run-794ce0ccd83546af81802ce311a1fa4d.
Three hypotheses used four canonical invocations including that control.
All 97 matching siblings and all 102 other physical body/reference tuples remain
protected. Non-code storage and publics remain exact. Target locals=260,
arguments=1 and flags=0x141C remain unchanged; native locals=256. Only its raw FPO
length changes. The first actual mismatch remains the frame immediate at +2.

The actual outside-window audit accounts for all 761 remaining instructions,
258 x87 operations, 137 operand references and 41 internal branches. It preserves
instruction/operation order and widths while accounting for 47 real ESP-home
changes. This is not byte-shift-only equality or an exception to strict original
comparison. The audit is `h3-outside-window-audit.json`, SHA256
`725a74a4fcc9657f76b12382c79c5e5934db5317918115cc3f674ce905b757c4`,
under `build/graphics-lightmap-type-proposal/`.

H3 still interleaves call-argument pushes with centroid Y/Z work where native
pushes afterward. Local homes differ. Arbitrary stack aliases, fault-time machine
state, complete x87 behavior and whole-function equivalence remain unproven.
No padding, guessed type size, volatile barrier, copied instruction, flag change,
array omission or original-byte normalization is used.

## Combined qualification and remaining work

Independent source/COFF review is retained at
`build/graphics-resource-fidelity-review/independent-review.json`, SHA256
`05a4569387c16f209a7601f23a9439c4cd5377affa97d9efbd99331e13a4d6cd`.
The complete experimental source trees are reachable under
`refs/reconstruction-candidates/20261128-mesh-signed-name-publication/` and
`refs/reconstruction-candidates/20261128-lightmap-live-centroid/`.

Combined canonical qualification is recorded under
`build/graphics-memory-fidelity-adoption/`. This is source-only batch two since
the preceding full test suite: the prior parser batch was one. The changed mesh
macro has only its two authenticated signed-name expansions. Complete-owner and
full-queue preservation, fresh 25-case calibration, relevant named tests,
fidelity/database audits, current exports, production linking and the normal
fresh actual-index hook are required. The final receipt binds actual results.

Both routines remain different, all matching forms/counts/byte unions stay
protected, and compiler-provided runtime provenance adds no source credit.
Literal executable equality, the full layout recipe, two clean target-identical
independent builds and native game smoke checks remain unfinished.

The [reviewed C baker](../ports/resource-lightmap-bake.md) also compares the binary32 lighting fractions and the final UV scale-before-division order under the original x87 precision modes.
