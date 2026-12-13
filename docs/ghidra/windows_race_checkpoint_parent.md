# Native checkpoint collision parent

Existing race owner, complete production decomp/src/race.c. RVA29a40/3718
is the no-argument checkpoint/collision parent called at434298. The existing
152-byte checkpoint record and26 canonical data bindings are reused. No DOS
implementation, instruction blob, emit directive, padding patch, comparison
exception or substitute production helper is used.

Fresh identity-first read-only Ghidra evidence is retained in
build/race-checkpoint-rectangles-ghidra.json, covering the entire parent,
307b0/5446 in4096/1350-byte reads,31d00/831 and256 data bytes at497ef8.
Original SHA256 is7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Prior complete parent/caller/constructor evidence is retained in
windows_race_checkpoint_data.md. Full parent fingerprint is
4f771d8f3ee828e2dc2b6db70c9a755179b08fb1e0dd7d9fede27d0ec8eccd90.

## Shared rectangle producer

All twelve307b0 type-9 emission sites write frame0, step358, age0 and lifetime31
before calling the actual100-byte particle copier34380. The original31d00
handler caches these fields, adds the step before rendering, computes signed
frame/1024, reads four DWORD coordinates and only then expires age>=lifetime.
For ordinary unchanged producer state, draws1..31 read frame indices0..10 from
497f48. The final four-word row ends at497ff8. Combined with the parent's
497ef8/497f18/497f38 selections, the verified contiguous window is256 bytes.
The end is derived from actual reader bounds, not the neighboring smoke table.
The texture word3 and the parent's particle lifetime2 are not frame counts.

The16 rows form a4-by-4 grid of64-unit rectangles. Integer coordinate generation
regenerates all256 original bytes. The one canonical writable
int32_t g_raceCheckpointTextureRects[16][4] at497ef8 serves the parent and the
future307b0 source through interior row5; no duplicate table or guessed96-byte
array is installed. These are consumed source views, not recovered historical
array declarations. Corrupted particle counters are not given new bounds checks.

## Native ABI and precision exception

The parent keeps extended x87 intermediates across selected binary32/binary64
spills, raw high/low packet copies, hardware FCOS/FSIN/FSQRT, unordered status-word
gates and real compiler-private ST0 FTOL calls. VC4.2 double and long double
both have64-bit storage; ordinary C scalar temporaries do not express those
80-bit live values or the private call interface. The earlier polygon and
impulse C witnesses document actual rounding/read-order failures in this chain.
This is a documented hardware/call-frame assembly exception, not a claim that
all conceivable C lowering is impossible or that a new complete C body was tested.

The source uses semantic global names, existing52-byte impulse/48-byte reflection
views, a measured180-byte frame and typed offset aliases for every home-frame
access. A CFG stack-depth check authenticates each alias across all877 native
instructions and requires entry ESP at RET. The unread four-byte alignment word
belongs to the measured original frame; no extra runtime storage is added.
Native branches, transient registers/flags, raw float-bit impact gating, live
pointer reloads, split stores, scratch retention and original error behavior remain.

The complete-unit candidate initially rejected unsupported conditional near-ptr
syntax and implicit x87 operand spellings. The accepted standard explicit forms
are retained in build/race-checkpoint-parent-candidates/syntax.c with pinned
compiler command/log/object and strict comparison. The complete3718-byte COMDAT
matches after verified relocation resolution; no original instruction bytes are
used as a production payload. All87 older race instruction arrays remain intact.

## Focused validation

The four complete units (race, FTOL, normalized random and CRT random) compile
with the pinned compiler. Their four strict comparisons match, including the
entire3718-byte parent. The paired probe runs248 cases:241 returns and7 guarded
memory faults. All877 parent instruction starts execute. Per-instruction
registers/flags, ordered accesses, full stack/data/input, faults and physical x87
state agree. Real source-built FTOL and RNG execute; polygon, impulse, audio,
raycast, reflection, spatial update, log and spawn are explicit controlled models.
There is no original-code fallback in the source lane. Ninety-eight independent
oracles check geometry, raw packets, volume, animation and sprite publication.
The kind4 NaN animation timer resets to zero through the native unordered gate;
an ordinary decompiled comparison would miss this behavior.

A separate original-reader-only proof runs the complete831-byte31d00 handler
with the compiled256-byte grid, at slots0,1 and199 for31 ticks each. All93 ticks
produce the independently calculated six UV pairs per slot, consume rows5..15
and reach exclusive high address497ff8, with one release at tick31 per slot.
Five graphics/log services are guarded models. This validates asset consumption,
not source31d00 equality or execution of the real graphics implementation.

Scripts and manifest-bound receipts are retained as
/tmp/probe-race-checkpoint-parent.py and /tmp/probe-race-checkpoint-rectangles.py,
with race-checkpoint-parent-paired.json, race-checkpoint-parent-cases.json and
race-checkpoint-rectangles-proof.json in their build directories. Exploratory
single-service-page predecode faults were fixture errors; the final probes map
two empty service pages and require a deliberate guard for every claimed fault.

## Validation boundary

The full source hierarchy still contains differing helpers and missing game/link
roots. Controlled parent and rectangle-reader evidence, fresh full comparisons,
compiled-data audits, staged/index checks and production-link diagnostics are
required. A relocation-aware parent match does not establish complete collision
execution, original executable layout, native game acceptance or exact EXE equality.
