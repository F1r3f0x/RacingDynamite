Current blend-parent/caller-slot follow-up: [windows_color_blend_builder_matching.md](windows_color_blend_builder_matching.md). Search remains three bytes different; the counts below describe the distance/step batch.

# Nearest-color storage and live palette stepping

Authenticated IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline21518b6 has525 relocation-aware matches,503 differences and one mapping
blocker among1029 reconstructed functions. Color owns search RVA28A0/155 bytes
and palette step RVA46480/109 bytes. The square initializer2260/67 bytes and
palette blend464F0/109 bytes are inspected dependencies and remain unfinished.

## Original evidence and callers

Identity-first readonly Ghidra receipts are build/color-distance-ghidra.json,
build/color-palette-ghidra.json and build/color-palette-callers-ghidra.json.
They bind complete root bytes and original caller windows. Independent PE scans
in build/color-distance-callers.json and build/color-palette-callers.json decode
all inventoried direct calls: three square-initializer calls, three nearest-color
calls and three Menu_Tick blend calls. No inventoried direct step call is found;
that is not proof that no indirect/non-inventoried consumer exists. No analysis
database or original executable is modified.

The existing square pointer47C67C, original center63ACD0 and written indices
[-299,299] remain unchanged. Source backing still has601 DWORDs; original
allocation bounds remain unknown. This batch adds no address correspondence,
capacity, data initializer or backing extent. Fixture tables are semantic test
inputs and do not establish original physical allocation bounds.

## Search: improved C, explicitly still different

Keep a volatile32-bit best-distance cell on the native stack, cache red before
loading the default best index from that cell, and track byte offset separately
from palette index. Advance offset by3 before incrementing index. Green and blue
remain live target reads at their respective pruning stages, and each stage
reloads the square pointer. Strict comparisons preserve the first tie and the
7F000000 default. Do not add clamping, range checks or repaired overflow behavior.

The retained complete C function is155 bytes rather than the baseline132. It
resolves all references but still differs in exactly three SIB bytes, offsets
45/76/108: the compiler chooses ESI+EDX where the original encodes EDX+ESI.
Both use the same address/segment in this target, but every differing byte remains
in the production comparison. Search is still different, not a function match.

Full-unit trials are retained in build/color-distance-c-candidates (48 forms),
color-distance-counter-c-candidates (32), color-distance-address-c-candidates (48)
and color-distance-alias-c-candidates (32). Their source declarations, live cells,
counter/update order and typed address expressions are preserved as experiments.
The closest form is form0-setup2-decl0. No pointer-integer variant is installed.

An assembly experiment recovered the addressing operands but the pinned inline
assembler shortened the original eight-byte stack initializer to seven bytes.
An initial typed-member spelling was rejected with C2411; the enum-offset form
compiled but remained154 bytes. Explicit/symbolic zero displacement forms still
shortened it; a displacement type hint failed with C2408. A mixed C/naked attempt
used EBP for its local and is rejected. Receipts remain in
build/color-distance-assembler-candidates and the focused build logs. No assembly,
trial frame, padding, raw opcode or patched instruction is retained for search.

Square initialization remains70 versus67 bytes after16 initial and20 further
C forms in color-distance-c-candidates and
color-distance-initializer-c-candidates. Its source, storage and comparison are
unchanged. These concrete compiler differences remain open work.

## Palette stepping: complete assembly exception

The original keeps current/destination pointers cached while reloading the target
pointer and step from caller slots. Input byte reads precede step consumption.
It publishes the target byte to a four-byte local slot without clearing its high
three bytes, retains the promoted current value in a separate word, and computes
absolute difference with CDQ/XOR/SUB. The high-side comparison is signed. Negative
steps are not clamped: even equal input bytes can take the increment path.

The decreasing path reloads only the low step byte; the increasing path reloads
the full word. Original byte subtraction/addition and store order retain wrap,
alias feedback, flags and partial-fault state. Caller-step feedback is observable
when destination overlaps the caller's step slot. The earlier C cached that
parameter and used a different private frame/absolute-value/branch form.

Full-unit C trials in build/color-palette-c-candidates cover16 step and16 blend
forms, including intrinsic abs, signed comparison, temporary lifetimes, branch
counter scopes and pointer locals. Another16 step forms in
color-palette-step-live-c-candidates try live parameter/byte-local storage. None
matches; the closest step form still differs in17 bytes. Trial stdlib inclusion
is not installed. Blend source remains unchanged and different.

The selected step is human-readable naked assembly with semantic labels and
typed offsetof constants. ColorStepFrame describes the existing44-byte borrowed
locals/saves/return/argument frame; ColorStepFrameLayout checks every offset,
pointer/integer width and the four-byte target union. It adds no runtime object.
All109 original bytes agree without NOPs, opaque instruction arrays, raw encoding,
extent trimming or compiler/profile changes. Public APIs and named types remain.

## Validation and limitations

The649-case two-leaf component executes192 search and457 step fixtures, with632
normal returns and17 memory faults, no processor trap and no service model or
original-code fallback. Both source roots execute at native addresses. Full
ordered memory/fault events, fixture/global storage, complete64KiB stack, GPRs,
flags/EIP and physical x87 state agree. Search's three instruction-byte differences
are separately asserted and remain visible to the production verifier.

Independent result/storage oracles cover176 searches and448 step cases. Ordinary
searches use full256-entry brute-force squared distances; custom signed/overflow
tables preserve staged pruning behavior. Step cases include signed extremes,
unaligned/overlapping buffers and caller-step feedback. Prior C differs in121
full states,17 fault states and12 public results/storage cases: four search cases
alias the native threshold cell and eight step cases alias the caller-step slot.
Faulted register contents are not counted as returned public values.

A fresh pinned /NODEFAULTLIB kernel32 fixture executes all14 complete baseline
and candidate color functions and real internal callees for6720 cases. It checks
independent arithmetic/alias/table/classification/nearest-color results and full
pipeline trace equality. Four other still-different C bodies change compiler
allocation despite unchanged text; all previously matched color code and all
non-code data/COMMON extents must remain preserved. The whole-unit fixture does
not certify original game behavior or arbitrary faults in its nine differing
functions. Bounded leaf evidence does not upgrade search to a byte match.

Full workflow,163 tests, compiled-factor checks, provenance/storage audits,
database and both dashboard exports, fresh production linking and the staged
rebuild gate remain required. LISA's disjoint mapping,12 link definitions,
original layout, two clean linked builds and native game acceptance remain open.
Relocation-aware function matching is distinct from exact executable equality.


Follow-up after1fb3052: build/color-search-final-candidates retains20 fresh
complete-unit C experiments (14 local optimization-pragma forms and six table
address expressions) and two complete-unit C++/C-linkage forms. None matches.
Sixteen C outputs retain exactly the three155-byte SIB differences, two have
155 bytes with123 differences, and two have245/152-byte extents. Both C++ outputs
have171 bytes. No source/profile/header change is installed, no zero displacement
is padded/encoded manually, and all three original differing bytes remain visible.
The original assembler's shortened stack initializer remains a separate concrete
constraint. Identity-first readonly bytes/xrefs are in build/color-search-final-
ghidra.json/log. Independent timezone-guard reconstruction continues separately;
these experiments do not resolve the exhaustive nearest-color mismatch.
