Current complete-owner C/C++ and definition-context follow-up: [windows_color_audio_source_context_controls.md](windows_color_audio_source_context_controls.md). All14 production color functions now match; historical search differences below describe older baselines. Pair arithmetic remains assembly-backed.

Current search/palette-step follow-up: [windows_color_distance_matching.md](windows_color_distance_matching.md). The counts and compiler-allocation observations below describe the arithmetic batch.

# Native RGB arithmetic and ordered transparency publication

Authenticated IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline2368eb8 has522 relocation-aware matches,506 differences and one
mapping blocker among1029 reconstructed functions. Color owns the complete
RVA2810/59-byte RGB pair average,2850/76-byte interpolation and2940/45-byte
transparency generator. Preserve their void public APIs and caller cleanup.

## Evidence and C limits

Identity-first readonly Ghidra receipts are in
build/color-arithmetic-raw-ghidra.json and
build/color-arithmetic-pair-callers-ghidra.json. These retain every original
instruction byte and original caller windows without changing program analysis.
An initial function-disassembly request failed because Ghidra has no function
definition at2810. Raw reads and independent complete-extent PE decoding supply
the evidence; missing Ghidra xrefs are not treated as absence of callers.

The authenticated inventory scan in build/color-arithmetic-callers.json finds
the pair average in both shading builders (calls402364/402401), interpolation
in the blend builder (402497), and transparency in race initialization (41B445).
The scan covers inventoried direct calls and does not prove that indirect or
non-inventoried consumers do not exist. All four full caller windows are read
through Ghidra and checked independently against the target.

Ordinary C already expresses most public results but cannot constrain the
registers and fault-time instruction ordering here. Fresh full-unit experiments
in build/color-arithmetic-g5-c-candidates retain24 forms per leaf: for/do/while,
register counter hints, pointer locals, operand/declaration order and a cached
inverse-alpha cell. None matches. Processor/Gy/O2/Z7 settings remain pinned and
unchanged, including the established color-only /G5 override. An earlier trial
accidentally omitted that override; its72 outputs in
build/color-arithmetic-c-candidates are rejected experiments, not profile evidence.
The corrected trials are the evidence for the selected assembly exceptions.

The three replacements are human-readable naked assembly with semantic labels,
ordinary arithmetic instructions and documented caller-slot offsets. There are
no emitted instruction arrays, raw opcodes, NOP padding, shortened ranges or
original-byte patches. Complete production color.c is still the compilation
unit. No address correspondence, data capacity, header or comparison changes.

## Preserved state and behavior

Pair averaging keeps its counter in ECX, output in EBX and inputs in ESI/EDI.
For each component it reads rgb2 before rgb1, performs the signed divide by2,
retains the otherwise unreachable high clamp265, then publishes a DWORD before
the next pair of input reads. Aliasing remains live. The loop and saved-register
stack retain original flags, residual registers and partial-fault state.

Interpolation caches the wrapping32-bit inverse256-alpha in ECX while reloading
alpha from the caller's stack slot for each multiplication. Writes can feed back
into that alpha slot or the input bytes. It keeps low32-bit products and sum,
then truncates the signed quotient toward zero. The counter increments before
division, and CMP occurs before publication, preserving flags on a store fault.
No range clamp or repaired overflow behavior is added.

Transparency uses destination-major/source-minor order. It always publishes the
destination byte and overwrites with source only for nonzero source:130816
stores for the65536-entry table. TEST precedes the first store, so guarded
destinations retain its flags. The original entry load, saved EBX, EAX table
cursor, ECX base and EDX source counter are retained. No return value or extra
storage is introduced.

## Validation and scope

The4881-case leaf component has4858 normal returns and23 memory faults, with no
processor trap observed. All three complete source leaves execute with no
service models or original-code fallback. Exact comparisons cover ordered
reads/writes, faults, every general register, EFLAGS/EIP, the complete64KiB stack,
all fixture storage and physical x87 state.4856 independent arithmetic/alias
oracles cover signed extremes, wrapping multiplication, unaligned/overlapping
buffers and caller-slot feedback. Two complete table oracles check all entries
and261632 independently ordered store events. The prior C has137 full-state
differences and23 fault-state differences, but no public-output difference in
these fixtures. Do not claim a public numerical defect from register differences.

Inline assembly changes register allocation in eight other differing color
functions despite their unchanged C text. They remain different. The existing
matched RGB average, all non-code data/COMMON extents and other modules must be
preserved by the full audit. A fresh linked complete-unit native fixture compares
all14 baseline/candidate functions, including their real internal callees:
6720 cases with independent arithmetic/alias/table/classification/nearest-color
checks and full pipeline trace comparison. It uses pinned compiler/linker,
/NODEFAULTLIB and kernel32, with no substitute color helper. This Wine fixture
does not run the original complete game or prove arbitrary faults in the ten
remaining differing color functions.

Full workflow,163 tests, compiled-factor checks, database audit, synchronized SQL,
inventory and both dashboards, a fresh production-link diagnostic and the actual
staged-index rebuild gate remain required for committing the batch. LISA's
disjoint code mapping,12 missing link definitions, original section/data layout,
two clean linked builds and native game acceptance remain unfinished.
Relocation-aware function matching is not exact executable equality.

## Current transparency C addressing and lifetime controls

Fresh identity-first original/caller records are in
`build/transparency-typed-c-evidence/original-evidence.json`, SHA256
`d17cc1c423924534d17a4e88cd307873354f5e8eaa002a244dba48803508c06b`
(four responses,two memory reads). Thirteen complete-color-owner C controls test
flat versus typed256-byte rows, signed/unsigned counters, real pointer/integer
cursors, counter declaration/lifetime order and branch-first forms retaining
both original ordered stores. All emit46 versus45 native bytes, preserve the
other13 matches and retain complete storage. The cursor is ECX rather than EAX,
so ADD needs a six-byte encoding instead of the native five-byte accumulator form;
argument/save, counter registers and TEST/store scheduling also remain different.

Reports are `build/transparency-typed-c-controls/report.json`,
`build/transparency-lifetime-c-controls/report.json` and
`build/transparency-branch-c-controls/report.json`. No production source, profile,
comparison or source-form change is adopted. Correct final table values and even
an equal public write trace do not establish the native machine/fault-state match.
