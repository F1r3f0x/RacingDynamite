# Primitive copy scheduling follow-up

Owner: `graphics_resources`, complete `decomp/src/graphics_resources.c`.
Authenticated Windows target SHA-256:
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Baseline eeaab16 has485 relocation-aware matches,490 differences and one blocker.
Affected RVAs:603E0/60430 (implementation),604D0 (incidental code generation),
60480/606D0 (rejected experiments;
production implementations retained). No headers, compiler flags, symbol
addresses, extents, layout assertions or comparisons change.

The kind3 and kind4 payload copiers previously emitted their complete74/75-byte
extents with four differing bytes each. Original offsets26/27 load the live
destination root into EAX, then offsets28/29 load the live source link into ECX,
then offsets2B/2C add32/41 to EAX. VC4.2 moved that ADD ahead of the source read.
Both original load order and resulting arguments were already preserved, but
instruction scheduling differed.

The retained source caches the destination root and source link, then uses an
empty `__asm { }` before calculating the output slot. This is a narrow,
code-free compiler scheduling exception: no assembly instruction is authored
or emitted by the block. Four ordinary C experiments (local temporaries,
reversed assignment order, precomputed output argument and input reuse) all
retained the same four differing bytes. `build/primitive-copy-matching-trials.json`
records each complete translation-unit manifest and result. The empty barrier
preserves load/load/ADD and both complete extents now relocation-match.
Allocation publication, original36/45-byte copies, unaligned kind4 link41,
NULL behavior and unchecked failure remain unchanged. Existing independent
kind tests and the descriptor dispatcher's kind3 source-writeback bug remain.

Identity-first Ghidra function metadata/decompilation/full disassembly/xrefs
are retained in `build/primitive-copy-matching-ghidra.json` (17 successful
requests). Raw authenticated bytes and all16 caller windows are retained in
`build/primitive-copy-matching-raw-ghidra.json` (21 requests). Original caller
VAs: kind3:45FFB0/4602C3; kind4:45FFCD/4602DD;
string:45FF29/460275/460CCD/460D32/460F42/461181/461261/46148A;
chain:4603BA/460410/460461/4606A0. Independent PE decoding checks the full
extents, scans all executable sections for direct call/jump transfers and
checks every caller against an inventoried instruction boundary.

String60480 remains a70-byte source COMDAT versus72 original bytes. Pointer
versus integer locals, signed counts, for/do loops, early index initialization,
parameter use and scheduling barriers did not recover original register
allocation: the original uses ESI for length and EDI for source, then transfers
the returned allocation from EAX to EDX before an EAX-indexed byte loop.
Chain606D0 remains76 versus78 bytes. If/else, goto, while and parameter-use
experiments did not recover the original NULL-block placement and ECX allocation
pointer with AL byte loads. A shared-exit while form emitted66 bytes and was
rejected. These are concrete unresolved compiler-shape differences, not missing
address mappings or new compile failures. Failed experiments are retained in
ignored `primitive-copy-loop-trials.json`, `primitive-copy-order-trials.json`
and `primitive-copy-formal-trials.json`. Production string and chain bytes
remain identical to eeaab16; no padding or instruction-byte copying is used.

Fresh validation builds the complete production unit and compares all14
functions in the projection/descriptor dependency closure. A new object-bound
supplemental probe executes that closure with malloc as its only service model,
complete code guards and no original-code fallback. It checks ordered fixture
data accesses, fault locations, callee arguments, data and x87 state, including
alias/callback cases and the source-writeback bug. Its current receipt records
actual case counts and remaining processor differences; it is supplementary to
strict complete-function comparisons, not a byte-match or native-execution
claim. All322 cases agree in that fixture/access/fault/callee/x87 scope, including
132 faults and80 independent oracles. General register/flags/IP states differ
in138 cases; normal cdecl preservation agrees. Native heap and x87 exception
execution remain unproven.

Adding the two local link temporaries also changes VC4.2 register allocation
in the source-unchanged, already-different kind1 copier604D0: it emits453 bytes
instead of447, against499 original bytes. Original count12/pointer16 and loop
reads remain in their observed order; the fresh322-case closure probe covers
this actual object rather than reusing the previous receipt. Its general
processor differences are138 rather than the earlier134, so no processor-state
improvement is claimed. `primitive-copy-kind1-codegen-ghidra.json` records a
fresh identity-first metadata/decompilation/disassembly/xref inspection (five
successful requests); caller VAs45FF43/46028F are independently decoded too.
Reusing input/source variables instead of new temporaries was tested and
rejected because it loses a payload-copier match. The other70 graphics bodies,
all readonly/mutable/common data and all98 other runtime units remain unchanged.
No existing match is sacrificed to recover these two routines. Full workflow and actual-index gates preserve all485 established matches
and regenerate SQLite plus both dashboard exports from genuine fresh reports.
Production linking, native heap/game/SEH/x87 exception behavior, the LISA region
blocker, original executable layout and whole-file equality remain unfinished.


## Chain-copy native schedule follow-up

Owner remains graphics_resources, complete parameter-chain copy606D0/78. Fresh
identity-first read-only build/chain-copy-return-ghidra.json authenticates the
whole function and every direct caller window. Original source filename/return
type remains unknown; the existing void cdecl interface is retained. Native
EAX is observable machine state: null input retains incoming EAX; otherwise a
positive final length overwrites only AL with the last copied byte, retaining
the allocation result's upper24 bits. Nonpositive length leaves the allocation
result intact. This is not a newly invented semantic pointer/count return.

The accepted complete-TU producer is build/chain-copy-native-revisit/native.c.
It documents a symbolic assembly exception after the prior full C loop/branch/
parameter forms and the current76-byte C baseline. It recovers the original
nonnull fallthrough, allocation capture in ECX before publication, AL byte copy,
8-byte output-slot stride and two distinct exit paths. Borrowed12-byte input
prefix and physical cdecl entry views derive the real0/8 fields and saved-stack
argument offsets; their assertion allocates no storage. No original instruction
payload, padding, helper/owner split, compiler flag or comparison change is used.
All other owner instruction/reference tuples, all data/COMMON and old assertions
must remain unchanged. No header or global address binding changes.

The current original/source comparisons and fresh execution receipts establish
only their stated scope. Exact executable layout/equality and native heap/game
execution remain unfinished. The original static tables in memmove are unrelated
to this routine and are not omitted or copied to claim a match.

Seven fresh complete-TU C candidates in build/chain-copy-c-current/result.json
(current loop, four empty scheduling barriers, publication-result expression and
allocation declaration order) all emit76 bytes. None is accepted. Native trial
changes only the chain-copy instruction/reference tuple; every other body,
runtime data/COMMON extent and established owner match is preserved.

Fresh paired execution uses all four actual source bodies: chain606D0/78,
allocator5F4A0/21, kind3 caller603E0/74 and packed kind4 caller60430/75. Only CRT
malloc is modeled. /tmp/probe-chain-copy.py records243 cases:211 returns,25 faults
and7 bounded walks, all109 original/source instruction starts covered. Each step
compares GPRs, EIP, EFLAGS and every captured x87 field/register, together with
ordered accesses, faults, full fixture and stack bytes. Independent output/slot/
raw-EAX oracles cover72 direct cases; parent payload/link oracles cover120 cases.
The corpus includes null/unaligned inputs, signed lengths, publication guards,
callback mutations, overlap, aliases, cycles, long walks and incoming DF. Bounded
walks are unfinished executions, not successful returns. Native heap, game and
exception delivery remain unverified. Fresh full-workflow and actual-index
objects must reproduce these checks before the batch is accepted.

## Current typed-view and compiler-context exclusions

After cf4844b4, identity-first original/caller evidence is retained in
`build/resource-copy-typed-c-evidence/original-evidence.json`, SHA256
`bb5252b764e430990be38fed9d9806e29cb232a287f00f285eb3121f950cc932`
(19 responses,15 memory reads). Five complete-owner C controls remove both empty
barriers and test actual typed36-byte link views, word cursors and the existing
packed45-byte field address. Both routines retain74/75-byte extents but differ
in four bytes: ADD is moved ahead of the live link load. All97 other matches and
complete storage remain. The original load/load/ADD and fault-time register state
are not recovered; both protected hybrid implementations remain.

A sixth control restores the best earlier string C body in the current owner.
It emits72 bytes but retains the SIB difference at offset29 and loses two sibling
matches. Six additional complete-owner controls test /Zi, /Zd and /G5 for the
ordinary payload and string sources. Debug-format changes do not fix the target
bytes; /G5 loses further protected matches. No flag or production source change
is adopted. Reports are `build/resource-copy-typed-c-controls/report.json` and
`build/resource-copy-debug-c-controls/report.json`. Failed C experiments remain
unfinished source recovery, not proof of original assembly.

## Matching C for both parameter copies

The established kinds 3 and 4 matches now compile without their empty assembly
barriers. The destination slot retains its volatile publication and reload.
An ordinary const source view produces the original link read before the
destination address calculation in both complete bodies. The earlier barrier
experiments remain historical evidence. [Complete-owner results and original
caller evidence](windows_primitive_link_c_recovery.md).
