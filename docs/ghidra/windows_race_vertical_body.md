# Vertical dynamics and body velocity

Owner: existing complete race.c. Complete originals Race_IntegrateVerticalBody/1013 and
Race_ClampBodyAcceleration/825 use cdecl int32 racer indices. Identity-first read-only evidence
is build/race-vertical-dependencies-ghidra.json; additional numeric and projection
xref evidence is build/race-vertical-body-data-ghidra.json. Original SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Full raw bodies, every reported caller window and independent246/192-instruction
listings are retained. Elimination23620/1144 was inspected but remains unsourced.

Vertical dynamics spills the ground delta, applies speed/slope tests, accelerates
vertical velocity by0.2 and subtracts it from Y. Ordered ground+5>Y clamps Y.
Airborne0 copies the delta; airborne1 selects -0.2/0.5 rebound above/not-above8,
clamps below/unordered -15, clears airborne and sets landing. Terrain IDs and
live terrain gates may emit type3 and type7 requests independently; overlap130
and a fatal delta can emit both. The second request retains the first request's
word7 and every untouched scratch word. It writes mesh -1/-2 after the real
publication boundary. Sound volume is FTOL(abs(velocity*64)+4096), signed-clamped
above65536 only. Unlike the preceding collision emitter, sound X/Z first pass
through FTOL and signed integer-to-binary32. A global finished/special first-racer
condition subsequently sets every racer after index0 to Y1800, with live count
and base reloads, even when the input racer never landed.

Body velocity spills DX/DZ differences and clamps each to +/-0.5; the original
lower test also replaces unordered inputs with -0.5. Native FSIN/FCOS uses
6.2831853071796-heading, explicit binary64 sine-product spills, extended sums
and separate live racer-base reads. It updates lateral/longitudinal rates,
applies their individual drags and upper/lower limits in original order, with
unordered upper bounds copying the stored limit. Player type7 writes six FTOL
projection fields and two low32 width/height*50 fields. Other player types retain
the whole projection state. Negative indices, wrapping offsets, NaN/overflow,
partial writes and exception behavior receive no added guard.

Twenty-two numeric doubles add176 readonly bytes: thirteen479B30/38/48..98
(50,4,0.05,0.2,5,8,-0.2,0.5,-15,-35,1024,64,4096) and nine479BB8..BF8
(0.5,-0.5,6.2831853071796,-3,3,0.15,15,10,0.4). Compiled initializer payloads
must equal the authenticated original eight-byte fields. No mutable backing is
added. Canonical racer/player state,100-byte scratch, count and projection-scale
cells are reused. Consumed views assert original484C stride,16/24-byte frames
and120-byte first-consumed projection prefix; these types allocate no storage.

The projection table has authenticated first consumed DWORD527F94 and indexed
200-byte stride; final consumed DWORD528008 is offset116. Fresh xrefs also identify
initialization writes inside unsourced1D190. These accesses prove no total array
capacity or allocation end. g_raceBodyProjection is therefore an incomplete
external byte array with a verified address correspondence and no definition.
Production linking reports this additional missing storage owner explicitly;
no count is inferred from adjacency or normal/default racer settings.

Complete-TU C candidates produce1028/764 bytes. Symbolic native schedules produce
1013/825 and preserve old matches. VC4.2's inline assembler drops the index for
register-first access to this incomplete array; symbol-first addressing emits
the verified indexed operands. Full comparisons reject the intermediate817-byte
body. This is a documented producer limitation, not permission to patch bytes,
truncate a range or fabricate a label. Both accepted bodies use actual typed
frame homes, existing callees and semantic constants; no _emit, instruction blob,
NOP padding, extra local, unit split, removed assertion or flag change is used.
Original reason for the particular native schedule/compiler settings is unknown.

The coordinator22680 remains unsourced; these two recovered children reduce its
remaining unsourced direct callees from11 to9. Matching these functions is a
relocation-aware object result, not a linked image, game acceptance or executable
equality. Spatial sound and the differing particle publisher remain modeled
boundaries in component execution. Native audio/pool, unmasked x87 exception
delivery and integration remain unfinished.

The fresh paired corpus has229 cases:222 returns and7 faults. Every246 vertical
and192 body instruction start and all16 actual FTOL starts execute in both lanes
(454 total). All1041 FTOL entries use the complete pinned production child.
Independent finite checks cover144 full vertical fixtures/service sequences,34
zero-angle body fixtures and33 complete eight-field projections. Six masked x87
profiles supplement terrain-boundary/overlap, slope, rebound, unordered, signed
index, count, live base, readonly, retained-tail and projection/racer-alias cases.
The real audio/publisher boundary may mutate velocity to exercise the original
volume upper-clamp path, which ordinary rebound bounds do not reach. All GPRs,
EIP/EFLAGS, captured x87 physical state, ordered accesses/faults, fixtures/globals,
stack and modeled service calls agree. No original-code fallback is installed.

Full workflow,171 tests, fidelity, data/ownership/provenance/history/export audits
and the normal actual-index rebuild protect615 prior matches. The production
link diagnostic remains unfinished and reports missing projection storage as
well as previous roots. SQLite, SQL, inventory and both dashboards record actual
results; no exact executable equality is asserted.

Later shared image-backing recovery: [windows_zero_fill_layout.md](windows_zero_fill_layout.md). The complete PE zero region supplies physical backing without assigning individual buffer capacities; the incomplete arrays/non-owning views and unchecked indexing remain. Historical linking limitations above are retained as prior results.

## Pure C ports

`Race_IntegrateVerticalBody` (`0x23aa0`, vertical body update) and `Race_ClampBodyAcceleration`
(`0x23f70`, body acceleration projection) now have assembly-free C
implementations in `decomp/src/race.c`. `Race_ClampBodyAcceleration` checks IEEE-754 NaN bits
directly so unordered inputs clamp to `-0.5` matching the original x87 status
gates under VC4.2 `/O2`. Contracts `race-vertical-body-v1` (18 cases, 15
mutation detections) and `race-body-projection-v1` (7 cases, 6 mutation
detections) verify final digests, ordered events and native Wine callers. Limits:
caller-saved registers/flags, unmasked FP traps and gameplay are excluded.
