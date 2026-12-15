# Windows Lisa geometry-to-span edge helpers

## Evidence and scope (2026-10-20)

Target is the authentic `Ignition/Ignition/IGN_WIN.EXE`, 915968 bytes, SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`,
preferred image base `0x00400000`. All addresses labeled VA include this base;
RVA is VA minus the base. These routines were absent from the FPO inventory.
Their boundaries come from complete reachable instruction coverage, direct
calls and returns, independently fingerprinted against local original bytes.

Ghidra MCP at localhost:8080 responds. The active authentic program is a
user-provided operating assumption, not an automated identity check. Bounded
decompilation requests at VA64E000 and64E200 report no defined function at those
addresses; this does not report no active program and does not invalidate
locally decoded instructions. No guessed decompiler function or DOS address is
used as provenance.

The PE section is literally named `code` and **lacks the execute flag**. All
bounded bodies are fully file-backed there. They are nevertheless direct CALL
targets in authenticated Windows instruction streams. Explicit nonexecutable
candidate import is appropriate; relabeling the section as `.text` is not.
Static analysis does not establish whether startup changes section protection,
or certify execution under native DEP settings. This feature does not change
image protection or claim a playable executable.

Run `uv run tools/inspect_lisa_edge_geometry.py` from the repository root.
It verifies the full target fingerprint, exact body hashes, reachable CFGs,
absence of overlapping instruction decodes or unvisited claimed bytes, bounded
incoming calls, section backing and active inventory nonoverlap. It also checks
original zero-initialized raster state. It writes no database/result records.
Incoming references are bounded to the authenticated bodies and caller below; they
are not a globally exhaustive cross-reference census. No raw disassembly is
committed.

| RVA | Semantic name | Bytes | SHA256 |
| --- | --- | ---: | --- |
| 0x24E000 | Lisa_InitRasterGradients | 500 | edf24e63acf034c5cfe3ae9c10b6ce67e228d98b6810b90cfbf761da6e5cc9cf |
| 0x24E200 | Lisa_BuildRasterPackets | 57 | 855e3fa1100a314e08ab9b8ca45082db89f5a0305faac6dcf780476621279d2f |
| 0x24E240 | Lisa_BuildRasterLeftEdge | 48 | 56382e9297be341aae40723cce4a581693b0f9c5477efb38c43a03f26250228f |
| 0x24E380 | Lisa_BuildClippedRasterLeftEdges | 229 | 6e2e7eeea1e91a7b0b1e6a12a72b7884ce0c0fcbb3f75e3c17e2681d08e33602 |
| 0x24E470 | Lisa_EmitRasterLeftEdge | 35 | 91cdf26fba9032aae3c87a49c52ffa5aa4bdac0005af39fad470908ceb700ece |
| 0x24E4A0 | Lisa_EmitClippedRasterLeftEdge | 58 | a82a99a2c320d7752ecb8661b576c6ea823547a470c058527286f94ab4d43053 |
| 0x24E4E0 | Lisa_EmitRasterPackets | 76 | 1562fc87ffaf8d392ec3b5fc8aceed1f644444f08b260e7639f46acc4cc83df5 |
| 0x24E530 | Lisa_ClipRasterEdgeToViewport | 539 | e7d117deb6e49921e196eb44f1675d080c2989d48c048297030fcf484ee0f287 |
| 0x24E74B | Lisa_ClipRasterEdgeAtRightBoundary | 63 | 52ed2e7c070353ee44d13b55b49332ac13fc9215993b17640fe007cf090ebd54 |
| 0x24E8A0 | Lisa_ClipRasterLeftEdgeToViewport | 314 | 266fc8928c44c1eb6ae115fb7e942d6ce38ce2670b5091e81e981222304d51fc |
| 0x24E9DA | Lisa_ClipRasterLeftEdgeAtRightBoundary | 29 | 88250a912fddbcf2bccd8006330b19624f4e96662888caaaf03e1ce97297e5ac |
| 0x24E790 | Lisa_InitRasterEdgeSteps | 267 | 2188247843aba6edef5dd162bfa36ed6df2f7c61a3c6545b577c321ac74df407 |
| 0x24EA00 | Lisa_InitRasterLeftSteps | 125 | 59bcf28acf07ad2bdd97da6ad31f66ee2aad4c4c1df79f342dae5a97bf3db1c5 |

### Right-boundary edge helper analysis

The additional call-target candidate at RVA0x24E74B is a complete63-byte body
ending at VA0x64E789 with one RET, no direct calls and every byte reachable.
Its caller is the independently fingerprinted268-byte routine at VA0x64E270
(RVA0x24E270, SHA256
`e601d80290c02cc3969ab5f8a70ef1c08402fd65ec7124f5197c3114114abd49`); the
call at VA0x64E334 targets0x64E74B. The helper takes its mutable32-byte edge
record in ESI and has no stack arguments. It returns immediately when signed
edge x1 is at or below the right bound VA0x0049CA34. Otherwise it computes the
signed high-word products of `(x1-right_bound)*U_gradient` and
`(x1-right_bound)*V_gradient`, subtracts the fixed-point results from u1/v1 in
that order, then stores the bound into x1. Gradients come from VA0x004BA5C0
and VA0x004BA5C4. EAX/ECX/EDX are scratch; ESI, EBX, EDI and EBP are unchanged.
These extents are verified from the local authentic PE and their reachable
instruction coverage. The clip-bound global's broader initialization/caller
provenance remains pending.

### Viewport clipping helper analysis

The 539-byte body at RVA0x24E530 is a complete no-call leaf ending at
VA0x64E74A. The authenticated clipped textured wrapper at RVA0x24E270 calls
it at VA0x64E29F. It clips the mutable ESI edge against signed top/bottom
globals at VA0x0049CA30/38, then against the right boundary at VA0x0049CA34.
When a horizontal clip removes an endpoint, it writes the displaced endpoint
to VA0x004BA638..4BA647 and marks VA0x004BA634. It consumes gradients at
VA0x004BA5C0/4. All three viewport bounds, the continuation flag and all four
continuation words are zero in the file-backed initial image. The routine has
no stack arguments and no nonvolatile-register side effects. Extent, body hash,
reachable instruction coverage and the bounded wrapper call are verified by
the read-only inspector; this is static provenance, not a runtime result.

## Reconstructed right-boundary clip leaf, 2026-10-20

`Lisa_ClipRasterEdgeAtRightBoundary` at RVA0x24E74B now lives in the direct
Lisa C89 owner. It adapts the original ESI edge argument (DEV-007) and models
the right viewport bound at VA0x0049CA34 as its separately owned global. Signed
comparison is expressed on unsigned words to avoid C signed-overflow or
out-of-range-conversion assumptions. The two signed high products retain bits
16..47 and update u1 then v1 before a final bound reload/store to x1, matching
the original volatile access order.

`uv run tools/verify_lisa_clip_right_edge.py --record` compiles the complete
production Lisa C89 translation unit and compares it with the fingerprinted
original body. It passes275 cases with identical endpoint bytes and ordered
writes, including 138 unchanged paths, signed boundary transitions, random
gradients and one access fault after the U write but before the V write. The
static inspector verifies the candidate extent and incoming call at
VA0x64E334 from the bounded clipped-textured caller at RVA0x24E270. This does
not validate the caller, viewport-bound initialization, native execution,
section protection changes or game rendering; no paired native probe exists.

## Reconstructed left-edge right-boundary clip leaf, 2026-10-24

`Lisa_ClipRasterLeftEdgeAtRightBoundary` at RVA0x24E9DA lives in the production
Lisa C89 owner (`decomp/src/lisa3d.c`). It adapts the original ESI mutable edge
argument (DEV-007) and references `g_lisaRasterClipRightBound` at VA0x0049CA34.
Signed comparison is expressed on unsigned words to avoid C signed overflow or
implementation-defined conversions. When `x1` exceeds the right bound, `edge->x1`
is clamped to `g_lisaRasterClipRightBound`.

`uv run tools/verify_lisa_clip_left_right_boundary.py --record` compiles the complete
production Lisa C89 translation unit and compares it against the fingerprinted authentic
29-byte Windows body in Unicorn. It passes 292 cases with identical endpoint bytes and
write events, including unchanged paths, boundary transitions, and an unmapped page fault.

## Reconstructed clipped left-edge emitter,left-edge viewport clipper, and clipped left-edge builder, 2026-10-24

- `Lisa_EmitClippedRasterLeftEdge` at RVA0x24E4A0 (58 bytes) emits one integer left-edge X per row while clamping values where `((x_integer - left_bound) & 0x80000000u) != 0u` (`cmp edx, esi; js`) to `g_lisaRasterClipLeftBound` (`VA0x0049CA0C`). Verified across 191 cases in `tools/verify_lisa_clipped_left_edge.py`.
- `Lisa_ClipRasterLeftEdgeToViewport` at RVA0x24E8A0 (314 bytes) clips mutable left-edge records against `g_lisaRasterClipTopBound` (`VA0x0049CA30`), `g_lisaRasterClipBottomBound` (`VA0x0049CA38`), and `g_lisaRasterClipRightBound` (`VA0x0049CA34`), publishing displaced X/Y continuation endpoints to `g_lisaRasterClipContinuation` (`VA0x004BA634..4BA63F`) in exact instruction store order. Verified across 309 cases in `tools/verify_lisa_clip_left_viewport.py`.
- `Lisa_BuildClippedRasterLeftEdges` at RVA0x24E380 (229 bytes) rejects edges outside top/bottom bounds while writing integer row bounds `g_lisaRasterClipTopRow` (`VA0x0049CA10`) or `g_lisaRasterClipBottomRow` (`VA0x0049CA18`) to `workspace[0]`, clips in-bounds edges via `Lisa_ClipRasterLeftEdgeToViewport`, emits primary rows and optional right-boundary continuation rows via `Lisa_InitRasterLeftSteps`, `Lisa_EmitClippedRasterLeftEdge`, and `Lisa_ClipRasterLeftEdgeAtRightBoundary`. Verified across 312 cases in `tools/verify_lisa_clipped_left_builder.py`.

## Reconstructed viewport clipper, 2026-10-20

`Lisa_ClipRasterEdgeToViewport` at RVA0x24E530 adapts the original ESI edge
pointer (DEV-007) and remains a leaf. It clips against signed top/bottom bounds
VA0x0049CA30/38, then the right bound VA0x0049CA34. The 20-byte continuation
record at VA0x004BA634..4BA647 is represented with C89 layout assertions; the
routine clears its enabled word after Y clipping and publishes removed X
endpoints in exact X/Y/U/V store order. Vertical and horizontal interpolation
retain the original unsigned divide checks, signed multiply-high arithmetic,
per-endpoint write order and final bound reloads.

`uv run tools/verify_lisa_clip_viewport.py --record` compares the complete
original 539-byte body against production C89 for308 cases. It passes with
identical edge, bound, gradient and continuation state plus ordered writes,
covering37 top clips,53 bottom clips,136 x0-above-bound cases,32 crossing
cases,171 x1 clips,74 continuation publications and65 matched fault exits
(63 divide faults and2 interrupt-hook exits). The target leaves all viewport
and continuation globals zero in the initial image. The comparison is still
Unicorn component evidence: no native paired clip probe, clipped textured
wrapper, geometry-parent call or whole-game rendering result is claimed.

## Reconstructed clipped packet builder, 2026-10-21

`Lisa_BuildClippedRasterPackets` reconstructs the complete 268-byte body at
RVA `0x24E270` (SHA256
`e601d80290c02cc3969ab5f8a70ef1c08402fd65ec7124f5197c3114114abd49`). The
body has 72 reachable instructions, one return, and six direct calls: viewport
clipping, two edge-step initializations, two packet emissions and right-boundary
clipping. The bounded incoming caller is the geometry routine at RVA `0x4FF60`.
The body is in the file-backed, non-executable `code` PE section; this does not
establish whether the game changes its protection before use.

The C89 entry adapts private `ESI=edge` and `EBX=workspace` inputs (DEV-007).
It preserves the top/bottom early-rejection stores, publishes the first packet
cursor at VA `0x004BA628`, emits the vertically/horizontally clipped edge,
then conditionally copies the saved right-boundary endpoint into the edge and
emits the continuation. The continuation row count at VA `0x004BA648` has its
own typed Lisa-owned global; the 20-byte continuation record remains at
`0x004BA634..0x004BA647`.

`uv run tools/verify_lisa_clipped_builder.py --record` compares the original
body and production Lisa C89 composition over 311 cases, complete RAM and Lisa
state snapshots, ordered stores, clipping branches and divide/interrupt exits.
Workspace and raster-state aliases are included. This is a Unicorn component
differential only: the clipped builder has no paired native probe; its geometry
parent, viewport initialization and scene integration remain unreconstructed.
The provisional C toolchain, original compiler identity, non-executable-section
runtime protection and playable-game behavior remain open.

## Reconstructed left-edge emitter, 2026-10-20

`Lisa_EmitRasterLeftEdge` at RVA0x24E470 is reconstructed directly in the
state-owning Lisa C89 module. Its typed cursor adapts the original EBX output,
EDX fixed-point X, and ECX count interface (DEV-007); it preserves distinct
integer/fraction X and step words. The loop writes one volatile DWORD before
advancing the wrapped fractional word and adding the integer step plus carry.
Unsigned arithmetic encodes the original signed `DEC`/`JG` continuation,
including the exceptional INT_MIN-to-INT_MAX transition without signed C
overflow. The global X step at VA0x004BA630 is represented with neighboring
correction tables and U/V steps in one 96-byte block, preserving verified
relative offsets and possible aliases.

The focused verifier compiles the complete Lisa translation unit using the
provisional 32-bit GCC C89 settings, then compares the original instruction body
and production C through Unicorn. It passes170 cases with exact output bytes,
private register/cursor outputs and ordered stores across zero, negative and
positive counts, wrapped values, randomized inputs and one protected-page
store fault. The separate native Win32 harness passes50 paired cases on the
original relocated PE body and relocated production DLL, checking caller
nonvolatiles, stack cleanup, output words and the same page-crossing access
violation. These are function-level component results; no normal-loader section
protection, parent geometry, startup, menu, scene rendering, input, audio, race,
original compiler identity or instruction equality is certified.

## Reconstructed packet emitter, 2026-10-20

`Lisa_EmitRasterPackets` at RVA0x24E4E0 is reconstructed in the same direct
Lisa C89 module. The verified shared block spans VA0x004BA5D4..0x004BA633:
the two eight-DWORD correction arrays begin at offsets0x00/0x20, U/V/X steps
at0x4C/0x50/0x5C, and uncharacterized holes remain opaque storage. Compile-time
C89 layout assertions pin its size and recovered step offsets. This relocates
the left-edge X step into the shared block without changing its semantic offset.

The typed packet cursor adapts EBX/ESI/EAX/EDX/ECX inputs and EBX/ESI/EAX/EDX/
EDI/ECX outputs (DEV-007). It retains correction lookup, U/V/X wrapping,
signed floor extraction, do/while DEC/JG behavior and exact U-at+4, V-at+0,
X-at+8 store order with intervening global loads. Focused differential
validation compiles the full production Lisa translation unit and passes197
original-versus-C cases, two live correction-table output aliases and one
ordered partial-write page fault, comparing cursor results, state, bytes and
memory events. The left-edge verifier also passes170 cases and its boundary
fault against the shared state. There is no native paired packet probe yet;
these are emulated component results, not native parent or game validation.

The gradient producer and unclipped builders remain separate dependencies,
followed by clipped helpers and the three geometry parents.

## Reconstructed edge-step initializers, 2026-10-20

`Lisa_InitRasterEdgeSteps` at RVA0x24E790 and
`Lisa_InitRasterLeftSteps` at RVA0x24EA00 are reconstructed in the same module.
Both adapt the original ESI edge pointer to a typed `const volatile` eight-word
edge view (DEV-007); volatile reads preserve instruction-ordered source access
when the edge aliases output globals. The shared block now names the recovered
start-U/V/X fields as well as the steps, while retaining the unclassified
clipped-output cursor at offset0x54.

The routines preserve the unsigned `dy <= 0x10000` branch, sentinel reciprocal
for dy<=2, quotient of 2^32 by dy otherwise, signed product bits16..47, and the
large signed-divide path with IDIV quotient-overflow faults. The textured path
stores V, U, X steps in order, then start U, V, X; the left path stores only X
step and start X. Its different X-start rounding uses arithmetic-shifted step
before multiplication. Wrapped edge differences, byte-fraction correction and
low-word arithmetic are preserved.

Focused differential execution compares the complete 96-byte state and ordered
global writes for each original body against the production Lisa C89 module.
The textured initializer passes195 cases with4 divide faults; the left-only
initializer passes193 cases with2 faults. These include fast/large path
boundaries, wrapped inputs, state-aliasing edges and quotient-overflow cases at
the V/U/X textured step positions and left X step, retaining earlier-store
prefixes. No native paired initializer probe or parent geometry/game runtime
claim is made. Next reconstruct gradient initialization RVA0x24E000, then the
unclipped builders.

Authenticated calling bodies VA44FF60 (1741 bytes),452050 (1815) and452800
(1723) each contain22 reachable direct calls and4 returns. They call64E000,
64E200 and64E240, their clipped siblings64E270/64E380, and the reconstructed
span at4558C0 or4559A8. Their exact hashes and call sites are checked by the
inspector. This establishes an actual geometry-to-existing-span relationship,
not reconstructed parent behavior. Parents are not imported by this feature.
The wrappers64E200/64E240 have exactly two ordered calls each: respectively
64E790 then64E4E0, and64EA00 then64E470. The remaining five bodies are leaves.

## State, ownership and layouts

The existing direct Lisa module (`decomp/src/lisa3d.c`) owns this rasterizer
state; original translation-unit filename and packing directive remain unknown.
This is independent recovery from Windows instructions, not adoption of DOS
renderer fields. A future implementation must declare the additional state in
the module manifest before reconstruction. Existing sampler globals at4BA5B4,
4BA5B8 and4BA5BC are shared with both complete span consumers and must not be
duplicated. `renderer.c` edge arithmetic can inform C89 arithmetic idioms only;
its separately located globals are not this state.

| VA | Recovered storage and role |
| --- | --- |
| 4BA584..4BA5B3 | 48-byte triangle: x0,y0,x1,y1,x2,y2,u0,v0,u1,v1,u2,v2; twelve DWORDs |
| 4BA5B4 | Existing sampler column-step byte; the next three bytes are separate opaque state |
| 4BA5B8 /4BA5BC | Existing packed fraction-step DWORD /texture-page pointer |
| 4BA5C0 /4BA5C4 | U /V gradient DWORDs |
| 4BA5D0 | Wrapped horizontal denominator |
| 4BA5D4..4BA5F3 | Eight U subpixel-correction DWORDs; slot zero is not written by gradient init |
| 4BA5F4..4BA613 | Eight V subpixel-correction DWORDs; slot zero is not written by gradient init |
| 4BA614 | Interpolated V intermediate |
| 4BA618 /4BA61C | Starting U /V, 16.16 raw values |
| 4BA620 /4BA624 | U /V per-row steps |
| 4BA628 | Separate clipped-output cursor; do not combine into the preceding scalar block |
| 4BA62C /4BA630 | Starting X /per-row X step,16.16 raw values |

The shared edge-emitter/initializer C declaration covers4BA5D4..4BA633
(96 bytes). All bytes are represented: correction arrays, intermediate/start
coordinates, three steps, and the opaque clipped-output cursor. Keeping it
contiguous preserves aliases when either the edge input or emitted packets
overlap correction tables and step storage; separate C globals lose this
original relative layout.

The local file-backed bytes4BA584..4BA633 are initially zero. Dynamic callers
can change them: preserve correction slot zero and holes rather than resetting
them based on static initial values. Integer arithmetic uses32-bit wrapping;
signed shifts/divisions refer to signed interpretation of those raw words.
Input position/UV fields use8 fractional bits in these instructions, becoming
16 fractional bits in the generated starts/steps. This does not prove a global
vertex type or all uses of caller object fields.

An edge input at ESI has eight DWORDs (32 bytes):
`x0,y0,x1,y1,u0,v0,u1,v1`. It is not the48-byte triangle layout.
Output workspaces begin with two DWORDs, followed by the existing12-byte
`V,U,integer-X` span packets or a4-byte integer-X array. Packet builder leaves
header word0 untouched; left builder writes it as the starting integer Y.

## Instruction-derived contracts

### Gradient initialization, VA64E000

No stack parameters; reads the triangle globals and writes gradients, correction
tables and shared sampler steps. EAX/EBX/ECX/EDX/ESI are scratch; EBP/EDI are
untouched. No stack cleanup other than RET. Normal flags and incidental scratch
results are not a public semantic interface. Parent recovery must check their
liveness before selecting a C wrapper.

Six leading byte touches read4BA610,4BA584,4BA5A4,4BA5C4,4BA5E4,4BA604 in
that order. Let `dy01=y1-y0` and `dy02=y2-y0` with wrapping. Equal differences
select ratio7FFFFFFF, including both zero. Otherwise unsigned DIV uses
numerator high=`dy01`, low=0 and denominator=`dy02`, followed by logical right
shift1. Zero divisor and quotient overflow must retain divide-fault behavior.

The horizontal denominator is signed product high-word of
`2*(x2-x0)*ratio`, minus `x1-x0`; all input differences/doubling wrap.
Interpolated V is the corresponding high-word for `2*(v2-v0)*ratio`.
U gap is the high-word for `2*(u2-u0)*ratio`, minusu1 plusu0. The branch test
is `denominator XOR SAR(denominator,31)`, **not absolute value**; negatives
produce magnitude-minus-one. Signed test greater than65536 selects signed
division of the sign-extended gap shifted16 by the denominator. Otherwise a
signed test greater than3 selects reciprocal IDIV of high1/low0 by denominator;
smaller magnitudes select80000000 for negative denominator,7FFFFFFF otherwise.
Small-path products take signed product bits16..47. V uses the same branch
and reciprocal with gap `interpolatedV-v1+v0`.

U gradient is stored before its corrections, then V gradient. Each correction
slot1..7 accumulates `SAR(-gradient,3)` with wrapping; slot0 remains intact.
Sampler column step is bits16..23 of negated U gradient. Packed fraction step
is high16 bits of ROR(negated U,16), combined with low16 bits of negated V
logically shifted8. Original divide overflow is not an arbitrary clamp.

### Reconstructed gradient initializer

RVA0x24E000 is now implemented in the production Lisa C89 module. The C records
cover the 48-byte triangle at VA4BA584, the gradient/denominator words at
VA4BA5C0, and the existing shared edge block. The verifier maps those records
onto the authentic 176-byte backing, then compares final bytes, ordered writes,
faults, and fault-visible state prefixes. The C routine preserves the original
store ordering: U gradient and corrections precede the V calculation, then the
sampler words are written before V corrections. It leaves correction slot zero
untouched and retains all divide-error paths.

`uv run tools/verify_lisa_edge_gradients.py --record` passes322 original/C
comparisons across random words and explicit ratio/denominator boundaries,
including exact write-event order. The matching-suite entry runs and records
the same contract. No paired native probe is available for this initializer;
this is component-only differential emulation and does not validate its calling
parents, production renderer, or a game frame. The original routine uses
scratch registers that the compiled C ABI does not expose as outputs; parent
register liveness must be recovered before end-to-end integration.

### Edge start/step initializers, VA64E790 and64EA00

Input ESI points to the32-byte edge. ESI/EBX/EDI/EBP are preserved;
EAX/ECX/EDX are scratch. Compute wrapped dy. The unsigned comparison `dy<=65536`
selects the reciprocal path; negative signed dy therefore takes the large path.
Reciprocal is7FFFFFFF for unsigned dy<=2, otherwise unsigned DIV of high1/low0
by dy. Steps use signed product bits16..47 with wrapped component differences.
Large dy uses signed division of sign-extended difference shifted16 by dy.
Textured initializer writes V step, U step, X step in that order. Left-only
initializer writes only X step.

Let `f=256-(y0 &255)`, including256 when Y is integral. Textured starts U/V are
`(component0<<8)+SAR(low32(f*componentStep),8)`. X start instead is
`(x0<<8)+low32(f*SAR(xStep,8))`. These operations cannot be algebraically
interchanged without changing overflow/rounding. Starting U, V, X stores follow
in that order. Left-only initializer computes just the same X start.

### Packet emitter, VA64E4E0

Input EBX=output, ESI=U, EAX=V, EDX=X16.16, ECX=count. Uses shared U/V/X
steps and correction tables. Offset `(X>>11)&1C` selects correction slot0..7.
Each iteration writes corrected U atoutput+4, corrected V atoutput, then
SAR(oldX,16) atoutput+8. U advances, X advances and V advances with wrapping;
the next correction offset is computed from newX. EBX advances12 bytes.
The exact U,V,X write order matters for overlaps and faults.

It is a do/while body: zero or negative counts still emit one packet. DEC/JG
loops exactly when the previous signed count was greater than1, including
correct INT_MIN overflow handling. Normal outputs are advanced EBX/ESI/EAX/EDX,
decremented ECX, and EDI holding the next correction **byte** offset. EBP is
clobbered with V step. Existing wrappers save/restore it. An explicit typed C
cursor would be an ABI adaptation; no assembly shim is authorized.

### Left-edge emitter, VA64E470

Input EBX=output, EDX=X16.16, ECX=count. It splits X into SAR(X,16) integer
and X<<16 fraction, and similarly splits the global X step. Each iteration
writes the integer DWORD, adds fraction, then ADCs integer step with the carry;
EBX advances4 bytes. This is also do/while with the same DEC/JG behavior.
Outputs: EBX advanced, EDX next **integer** X (not16.16), EDI next fraction
word, EAX integer step, ECX decremented count. EBP is clobbered with the shifted
fraction step; ESI is untouched. These differ from packet-emitter outputs and
must not be forced into its cursor contract.

### Workspace builders, VA64E200 and64E240

Input ESI=edge pointer, EBX=workspace base. Both save/restore EBP, compute
`SAR(y1,8)-SAR(y0,8)`, store header count at+4 and skip only for **zero**.
Left builder first stores SAR(y0,8) atheader+0. Negative count is not rejected.
Textured builder leaves header+0 unchanged. Nonzero paths call the matching
start/step initializer, load globals into the emitter's private register ABI,
advance EBX8 bytes past the header and invoke the complete emitter. No modeled
row producer is justified. Normal register outputs depend on skip versus emit
path; parent liveness must decide which become explicit C interface outputs.

#### Textured builder reconstruction

RVA0x24E200 is reconstructed as `Lisa_BuildRasterPackets` in the production
Lisa module. Its C interface names the authentic ESI edge and EBX workspace
roles. It computes the signed-shift row endpoints with 32-bit wrapping, writes
only header DWORD+4, skips helpers only when that count is zero, then composes
the verified edge-step initializer and packet emitter at workspace+8. A
negative count enters the do/while packet path as in the original. The first
header DWORD remains caller-owned. `uv run tools/verify_lisa_workspace_builder.py
--record` passes197 original/C comparisons, including exact external write
events and edge-state bytes, zero/negative/positive row counts, a live input
alias with the header, an edge view into shared state, divide-fault behavior,
and one output guard fault. No native paired builder probe or geometry-parent
integration is claimed. Extreme INT_MIN row counts remain unexecuted because
their interaction with the original emitter's signed loop needs bounded
analysis.

#### Left-edge builder reconstruction

RVA0x24E240 is reconstructed as `Lisa_BuildRasterLeftEdges` beside its textured
sibling. It stores `SAR(y0,8)` at header+0 before reading `y1`, then stores the
wrapped row count at header+4. Only a zero count skips the left-step initializer
and integer-edge emitter; nonzero calls use the same workspace+8 convention but
write one signed integer-X DWORD per row. The first header store order remains
observable when the input aliases the workspace. `uv run
tools/verify_lisa_left_workspace_builder.py --record` passes197 original/C
comparisons, including the 96-byte edge state, exact write order, both header
aliases, zero/negative/positive rows, helper faults and a bounded output guard
fault. No paired native builder probe or geometry-parent integration is
claimed. Extreme INT_MIN row counts are not executed; see the textured builder
limitation above for the original emitter-loop boundary.

## Completion and remaining work

All seven records have independently authenticated extent, classification and
ABI. RVAs0x24E470,0x24E240,0x24E200 and0x24E000 are reconstructed with fresh
compilation and differential emulation; only the left-edge emitter has bounded
native Win32 results. The other three remain analyzed only. The static
inspector is an analysis/provenance check, not runtime validation. Clipped
builders0x24E270/0x24E380 and their clipping helpers remain separate complete
dependencies; no placeholder success or approximate polygon pipeline is
permitted. Afterwards reconstruct the three geometry parents and real scene
consumers. Original compiler identity, linked instruction equality and whole-game
startup/menu/render/input/audio/race acceptance remain open.

### Native opaque right-boundary call

The opaque clipped builder calls VA `0x64e9da` at `0x64e428` with the
mutable edge in ESI. No edge argument is pushed. On the signed clamp path
the leaf reads x1 and the right bound again, subtracts the second bound from
the second x1 in ECX, and uses a third bound read for the published endpoint.
This leaves the subtraction flags live. The previous 60-byte C adaptation
discarded the subtraction, eliminated the second endpoint read and used two
bound reads. An ordinary cdecl argument also changes the entry stack.

The private-register assembly restores the 29-byte leaf and all three
absolute bound operands. The C builder supplies ESI explicitly. Its full
extent still differs from the native 229-byte builder. The textured clamp
at VA `0x64e74b` remains a separate reconstruction.

### Native textured right-boundary call

The clipped textured builder calls VA `0x64e74b` at `0x64e334` with
its edge in ESI. The original compares x1 with the right bound, reloads
both on the clamp path, and retains their difference in ECX. It uses two
signed 64-bit products and extracts bits 16 through 47 of each to update
U and then V. A third read of the bound supplies the final x1. The previous
262-byte cdecl compilation reads x1 only once. The private register entry,
ordered reads, partial-register products and arithmetic flags justify the
symbolic assembly in the complete LISA translation unit.

The authenticated HIGHLOW operands identify five references to the U
gradient at VA `0x4ba5c0`, four to V at `0x4ba5c4` and ten to the
horizontal denominator at `0x4ba5d0`. These are offsets 0, 4 and 16 of
the existing 20-byte gradient record. The two multiply operands in the
63-byte clamp resolve to this record with addends 0 and 4. The caller still
has a C workspace and cursor adaptation around the native edge entry.

### Initialized raster workspace

The original writable file data at VA `0x4ba580..0x4ba64b` contains 204
zero bytes. Across the eighteen inventoried users, 403 relocated operands
reference this range. The compositing-page pointer starts the span. The
triangle begins at offset 4, the opaque column step at 52, the fraction step
at 56 and the texture-page pointer at 60. The gradient record follows at 64,
the edge state at 84, the continuation at 180 and its row count at 200.
All 24 DWORD positions of the 96-byte edge state have relocated references.

Putting nine individual definitions in this order leaves extra alignment
before the triangle, gradients and edge state. The numeric producer in
`decomp/metadata/lisa_raster_state.c` compiles their existing type sizes and
the entire initializer. The section-relative label recipe preserves the
original offsets while allowing the linker to place the whole span. Production
link validation checks writable file backing, the complete initial contents,
and the address of each view.


The pinned linker emitted nonzero reserved bytes in its MISC debug record
using absolute paths for both renderer metadata inputs. Changing only the
response-file name or making every input path relative retained those bytes.
Three links using byte-identical local copies of the two initialized objects
produced zero reserved bytes and passed the complete overlay check. The main
link records the local names and both file hashes. The private-symbol link
uses the same verified object contents in its separate directory.

### Opaque row builder and its two native register callees

At VA `0x64e240`, ESI addresses the edge and EBX the output header.
The builder writes the first scanline and signed height before testing for
zero. It saves EBP across the call to the emitter. The initializer at
`0x64ea00` reads y0 before y1, chooses the reciprocal branch on unsigned
heights through 65536, and uses signed division above that threshold.
Both paths write the X step at edge-state offset 92 before loading the
initial X from offset 88 in the builder.

The emitter at `0x64e470` carries the fraction in EDI and propagates its
carry into the integer X in EDX. DEC/JG uses signed overflow as well as
the zero and sign flags. In particular, starting with ECX = 0x80000000
emits exactly one row. The prior cursor-based C emitted additional rows.
The pinned compiler generated 137, 161 and 401 bytes for the former C
emitter, builder and initializer. Their native register interfaces and
the live carry between the two additions justify symbolic assembly.
The three triangle parents pass the edge and row destination in ESI and
EBX. The clipped builder also uses the initializer's ESI interface.

### Clipped opaque rows and viewport continuations

The clipped row builder at VA `0x64e380` takes the same ESI edge and
EBX workspace as the raw builder. For a rejected edge it writes zero
rows and the appropriate integer boundary. Otherwise it runs the
viewport clipper, publishes the first output address, and saves EBX and
ESI across emission. A second segment reuses the saved output address
when the clipper sets the continuation flag. Only the first run publishes
its advanced cursor.

The viewport clipper at VA `0x64e8a0` rereads the live edge and bounds
as it clips the top, bottom and right sides. The right crossing preserves
the original endpoint in the shared continuation record. Only the last
crossing handles equal numerator and denominator by selecting all one
bits before halving the ratio. EDX:EAX division and signed high-product
updates preserve the native reads, stores and flags. VC++ 4.2 initially
emits 322 bytes of symbolic assembly. Local size optimization selects
the eight implicit-one shifts and recovers the full 314-byte extent.

The emitter at VA `0x64e4a0` loads the integer left limit once into ESI.
It chooses the output from the sign of X minus the bound and uses the
signed DEC/JG condition for the next row. EBX is the returned cursor.
The former cursor-based C compiled to 173 bytes for the 58-byte routine.

The context dispatcher writes the unshifted left, top and bottom values
to VA `0x49ca0c`, `0x49ca10` and `0x49ca18` through relocation operands
at RVA `0x4f11b`, `0x4f124` and `0x4f15e`. The emitter reads left at
`0x24e4b8`. The builder reads top and bottom at `0x24e394` and
`0x24e3b2`. The two further reads of bottom are in the lookup scanline
routine at `0x54811` and `0x54821`. These eight relocations account for
all direct original references to the three integer bounds.

### Textured packet emission

The raw builder at VA `0x64e200` writes the signed height to header
word one. It retains header word zero even on the zero-height exit.
ESI and EBX carry the edge and workspace. The initializer at `0x64e790`
publishes V, U and X steps in that order. It multiplies the U and V
steps before shifting to find their starts, while X shifts the step
before multiplication. The high half of EDX:EAX participates in both
the reciprocal and signed division paths.

The emitter at VA `0x64e4e0` takes U in ESI, V in EAX and fixed X in
EDX. EDI indexes two correction arrays by byte offset. Each row stores
corrected U, corrected V and integer X, then advances EBX by 12.
DEC/JG uses the signed decrement flags for the row count. Both the raw
and clipped builders pass these registers directly. The clipped builder
publishes the first run's returned EBX for the continuation.

The previous cursor and stack interfaces did not preserve the native
register outputs, high-product arithmetic or memory access sequence.
In a complete VC++ 4.2 trial, putting EDI before the global and a field
constant in brackets silently dropped EDI from both correction loads.
Indexing each typed array member with EDI emits the original operands.

### Textured viewport clipping and continuation

At VA `0x64e530` the viewport clipper updates V, U, then X for top
and bottom crossings. Right-edge intersections interpolate U, V, then Y.
When both ends exceed the right bound, the code reloads the bound and
uses both signed gradients for each endpoint. The final crossing alone
substitutes all one bits when the ratio numerator equals its denominator.
The private ESI input, live rereads, and EDX:EAX products and divisions
are retained in symbolic assembly. Local size optimization recovers
the original one-bit shifts in the complete 539-byte function.

The builder at VA `0x64e270` preserves the caller's EBP and passes
the first emitter's returned EBX to the continuation. It copies all four
endpoint components and reuses the textured right-boundary clamp before
issuing the second packet run. The signed-height zero exit leaves header
word zero alone. The nine calls in the three triangle parents use the
same ESI/EBX interface as the raw builder.

The original uses a six-byte conditional jump at VA `0x64E2F5` to
the POP EBP at `0x64E37A`. VC++ 4.2 shortens a named label at this
distance. Moving the targets to C labels or changing local optimization
also changes other branches. The location-counter expression already
used by the graphics edge builders preserves the 133-byte distance
from the start of the near branch to the epilogue. The complete
268-byte contribution agrees after relocation resolution.

The complete Ghidra byte read agrees with the authenticated PE.
A scan of the original text finds the nine CALL instructions at
VAs `0x45047C`, `0x450555`, `0x450608`, `0x4525B6`, `0x45268F`,
`0x452742`, `0x452D0A`, `0x452DE3` and `0x452E96`. All reach the
same ESI/EBX entry. This fixes the extent of one body in the writable
`code` section. The triangle parents, other differing bodies and the
section's absolute placement remain unfinished.

### Native gradient initialization

The authenticated 500-byte leaf at RVA `0x24E000` starts by loading
the triangle address into EBX and reading six bytes in order, including
three reads through that live base into the adjoining raster state.
The ratio path performs native unsigned DIV with EDX as the high word.
The horizontal denominator selects a signed reciprocal, its saturated
limit or the wide-span signed divides. The small-span path reuses the
reciprocal for V. Both paths publish U and correction entries 1 through 7
before rereading the V inputs. The final stores publish the packed
negative gradient steps and the seven V corrections.

The previous C leaf compiled to 1,357 bytes. It simulated the unsigned
ratio and reloaded the horizontal denominator for V even on the reciprocal
path. The symbolic assembly retains the original memory and fault order
and the native EBX and ESI clobbers. Local size optimization selects the
original two-byte shift by one at `0x64E03E`. The complete 500-byte body
agrees after resolving its references to the authenticated raster backing.

The original triangle parents call the leaf from VAs `0x450106`,
`0x4503DF`, `0x45221B`, `0x452519`, `0x45299D` and `0x452C6D`.
The three adapted C parents still have one call each. They save EBX and
ESI around that call to protect their live C values. The complete parent
bodies remain different.

### Writable code section placement

The authenticated viewport clippers at VAs `0x64E530` and `0x64E8A0`
start on 16-byte boundaries. Their right-boundary helpers at `0x64E74B`
and `0x64E9DA` follow immediately after their respective returns. The
renderer clamp at `0x64F489` also immediately follows its clipper. The
existing packet builders and clipper callers retain their complete bodies
and symbolic call targets.

The pinned compiler's size optimization preserves the two clippers'
shift encodings but sets one-byte COMDAT alignment. The right-boundary
leaves receive 16-byte alignment. The production link derives the required
boundaries from the original extents and rewrites only those five COFF
alignment fields in link copies. The gate verifies all 26 relative body
positions and extents, the 5,527-byte virtual size and the 5,632-byte raw
size. The absolute section RVA and 150 inter-function padding bytes still
differ.

### Source-generated raster padding

Read-only Ghidra reads of the complete file-backed section agree with the
authenticated PE. Twenty intra-unit gaps contain repeated XCHG EBX,EBX
instructions, with a final NOP for odd lengths. Three initialized zero bytes
at section offset `0xA7D` separate the LISA and renderer groups. The 105 bytes
after the virtual end are zero. None of these ranges carries a base relocation.

The producer assembles one complete instance of each instruction and compiles
the three zeros from a C initializer. The authenticated routine extents
determine each gap length. Production packages those contributions in the
existing raster marker object, orders them between the complete functions,
and sets one-byte alignment in the affected link copies. This preserves the
existing linker object count and debug-overlay validation. The linked map and
image verify every gap, the file-alignment tail and all 26 body positions.
The section's absolute RVA and relocated operands still differ.

The [current complete C left-edge right-bound clamp](../ports/lisa-left-right-clamp.md) retains the original repeated reads and adapts its discovered register caller to cdecl. The comparison, direct native clamp checks and original textured-parent continuation pixels qualify this leaf with the pinned compiler. Historical verifier counts above remain separate; the clipped builder, viewport clip and emitters stay open.

The [complete C left-step initializer](../ports/lisa-left-edge-step.md) qualifies the reciprocal/signed-division branches, initial-coordinate rereads and original faults with the pinned compiler. Three discovered register callers now pass cdecl arguments. The wider builder/emitter/viewport migration remains open.

The [complete C raw-left builder and emitter](../ports/lisa-raw-left-edges.md) qualify ordered header writes, live child-return reads, split carries and signed `DEC/JG` overflow behavior. All nine sites in the three hybrid parents use typed C builder calls. Those parents and the clipped/packet/row dependencies remain open; native coverage checks supplied geometry in all three modes.

The [complete C clipped-left builder, viewport clip and emitter](../ports/lisa-clipped-left-edges.md) now qualify continuation publication/order, paired-ratio faults, cached versus reread endpoints and wrapped-sign clamping. All nine clipped-left parent sites use typed C calls. The original 84 parent pixel planes include both one- and two-emission clipped paths in every mode. Earlier open-status statements describe their historical checkpoints; packet/gradient/row dependencies and the three hybrid parents remain open.

The [complete C ordinary-packet builder, step initializer and emitter](../ports/lisa-raster-packets.md) now qualify component read/publication order, distinct U/V versus X rounding, live row corrections/steps and exact normalized cursor results. All nine ordinary parent sites use typed C builder calls. The still-open clipped builder explicitly adapts its two step and two cursor calls; its changed branches use symbolic labels. Native originals cover all three parent modes plus exact step/packet words. Historical reconstruction counts remain separate; gradient, clipped-packet, viewport and row dependencies remain open.

The [complete C shared gradient initializer](../ports/lisa-raster-gradients.md) now qualifies six byte reads, cached Y0, delayed denominator/interpolated-V publication, the sign-XOR negative threshold, reused small-span reciprocal and cached negative-gradient packing. The original entry selects its own backing, correcting the older EBX-input description. Native state/pixel checks cover both original sites in all three parents; historical 322-case claims remain separate. Clipped packet/viewport and row dependencies still keep those parents open.

The [complete C textured viewport, right-bound clamp and clipped-packet builder](../ports/lisa-clipped-raster-packets.md) now qualify V/U/X clipping order, individual versus paired continuation saves, cached compensation distance, live gradient/bound reads and the unpublished second cursor. All nine clipped-packet parent sites use typed C calls. Native controls add three full original endpoint/workspace/state results, including true UV clamping. The parents remain hybrid for span-row and dispatch dependencies; earlier open-builder statements describe historical checkpoints.
