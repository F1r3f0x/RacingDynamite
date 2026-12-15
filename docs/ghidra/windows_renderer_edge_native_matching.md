# Native edge initialization and ordinary builders

Owner renderer; baseline b4d1b9c has681 relocation-aware function matches,
403 differences and zero blocked comparisons. This batch restores three complete
original bodies without changing any original range or fingerprint:

| Routine | RVA | Original bytes |
|---|---|---|
| Gfx_InitializeTriangleEdgeSteps | 24F4D0 | 199 |
| Gfx_BuildCorrectedTriangleEdge | 24EC00 | 59 |
| Gfx_BuildRawTriangleEdge | 24EC40 | 59 |

The authenticated target SHA256 is
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Identity-first readonly Ghidra evidence is retained in
build/renderer-edge-native-ghidra.json. Complete independent original decoding
and eighteen original caller windows are in
build/renderer-edge-native-original.json and -original-callers.json.
Earlier expression/interface analysis in windows_edge_steps.md and
windows_ordinary_edges.md remains historical; its retired behavioral receipts
are not reused as current evidence.

## Original interfaces and instructions

The initializer consumes the packet in ESI and preserves EBX/ESI/EDI/EBP.
EAX/ECX/EDX and flags are live scratch outputs. Ordinary builders consume the
packet in ESI and header in EBX, preserving only EBP. They read Y0, store its
arithmetic-shifted start, then read Y1 and store count; only zero skips work.
They call the real initializer, reload header count, load initial V/X/U in that
order, advance EBX by8 and call the actual corrected/raw emitter. Their original
register outputs and partial-fault stacks are not ordinary C value-call APIs.

Symbolic naked assembly restores these private ABIs, the real three IDIV
instructions and exact live read/store schedule. The baseline C initializer
emits959 bytes, and builders135 each; the complete native bodies now compare
as199/59/59 bytes. This documented assembly exception addresses original
register inputs/outputs, IDIV overflow and fault state, not a C calling convention
invented to fit an instruction difference. Formal pointer declarations and
existing unused locals retain the old complete-unit declaration context;
no ordinary C call uses those address-only private declarations.

The peculiar V/U numerator uses high=sign(delta), low=delta<<16; X instead uses
high=SAR(dx,16). They are not interchangeable mathematical scalings. Division
truncates toward zero and faults on a nonrepresentable signed32 quotient.
Store order remains V increment, U increment, X increment, initial U, initial V,
initial X. Earlier stores persist if a later IDIV faults. Wrapped height and
absolute-X adjustments, NEG of INT_MIN, repeated packet reads and low32 products
remain unchanged. Existing shared backing permits writes to affect subsequent
packet/header/state reads; no snapshot, guard or guessed capacity is added.

The ordinary builders retain zero-height skips and all nonzero counts. Raw's
callee decrements only CX: a negative header count can still emit multiple
records when its low half is positive. Corrected's callee uses DEC ECX/JG.
Both real emitters are the established complete matches from b4d1b9c, with no
substitute callee or duplicated kernel. No split flag/continuation publication
or clipping behavior is added to ordinary builders.

Three local cdecl Packet adapters preserve the existing typed callers: one saves
ESI and loads the packet for the initializer; two save all C nonvolatile registers
and load ESI/EBX for the ordinary builders. Four unfinished triangle parents and
the two clipped C builders call these real adapters. They own no original RVA
or extra original-function match. The shared header, named types, every existing
layout assertion, global correspondence, numeric backing and comparator remain
unchanged. All declarations and adapters stay in the complete renderer unit.

## Fresh bounded validation

The complete-TU source/command/object trial is retained in
build/renderer-edge-native-trial/. The three complete focused comparisons agree,
317 new original bytes. Existing source statements in six typed callers change
only to invoke the explicit Packet adapters. Three otherwise unchanged C siblings have these measured pinned compiler effects:

| Routine | RVA | Prior/current bytes |
|---|---|---|
| Gfx_PrepareTransformedSprite | 0x68c70 | 1416/1410 |
| Gfx_ComputeTriangleGradients | 0x24ea80 | 1200/1200 |
| Gfx_ClipAndSplitTriangleEdge | 0x24f270 | 3618/3606 |

They remain different, without new whole-function execution or match claims.
All twelve changed old tuples are renderer-owned: three kernels, six typed
callers and three compiler effects. All118 other complete owners and1077 of1089
old physical function/reference tuples must remain unchanged. Three new adapters
bring the physical total to1092. All681 established matches remain protected.


/tmp/probe-renderer-edge-native.py executes original and source lanes separately
through all five actual private bodies (438 original bytes). No service model or
original-code fallback is available to the source lane. Paired instruction-start
GPR/flags/physical-x87 state, complete ordered valid accesses plus fault events,
stack/data and final registers agree. A separate mutable-memory integer oracle
checks all live reads/stores, signed paired-word division, count rules, aliases
and partial faults. Initial fixture logging included an unsuccessful unmapped
write as a successful access; that observer error was fixed before acceptance.
The passing focused probe has347 cases:246 returns and101 faults, including73
actual divide faults; all140 instruction starts and15457 live alias dependencies
are covered. This is bounded component execution, not native original game play.

/tmp/native-renderer-edge.py links all119 complete code owners, two complete
numeric data producers, three code-free metadata objects and eight real original
import libraries with pinned LINK/NODEFAULTLIB. An independent C signed64/word
oracle uses the real separately audited production integer runtime helpers, while
the production initializer executes its own three IDIV instructions. Both actual
ordinary builders execute the real initializer and emitters. All three actual
Packet adapters are exercised with nonvolatile-register/stack checks. Separate
runs check three IDIV overflow sites, packet/header/record access faults and a
nested builder-to-initializer divide fault, including stored prefixes and real
fault-stack return addresses. Predicted fault inputs skipped by the normal-return
observer are reported separately and are not counted as native returns.

Final completion and the actual-index staged gate retain literal compiler objects,
commands and support producers before temporary cleanup. The complete production
link must prove all1092 compiled functions, including three new Packet adapters,
with114 original imports and no unresolved/duplicate symbols. The native observer's
six unrelated private-operand audit blockers are distinct from that production
COFF-companion proof; all eight relevant private/adapter bodies must be verified.
SQLite and both dashboards are regenerated from genuine full comparison results.
Tests, fidelity, export/audit checks and source/data/reference preservation remain
required. Expected totals are684 relocation-aware matches,400 differences and
zero blockers,158465 matched bytes. Complete triangles, original absolute image
layout, native game acceptance, two clean identical builds and exact executable
equality remain unfinished.

The [reviewed C initializer](../ports/renderer-edge-steps.md) uses a cdecl packet parameter at all six callers and retains quotient publication before later faults.

The [reviewed complete C emitters and builders](../ports/renderer-edge-builders.md) use an explicit private emission object, preserve the original decrement-overflow branch behavior and retain the public rasterizer boundary at all original call sites. Their behavioral contracts supersede the former register/byte-layout requirement for these six definitions.
