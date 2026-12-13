# Windows CRT single-byte stream pushback

This batch owns `ungetc` at RVA `0x734A0`, the complete136-byte original extent,
in the independent whole `crt_pushback` production unit. Its original filename
and translation-unit boundary are unknown; no existing unit is split or edited. Baseline commit `d6d3629` has388 relocation-aware matches,
457 different and two blocked among847 reconstructed functions.

## Original instructions, callers and ownership

The authenticated915968-byte Windows image has SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
`build/crt-ungetc-next-ghidra.json` retains nine successful project-local requests:
program identity first, then complete metadata/decompilation/instructions/xrefs
for `0x4734A0` and the actual `_getbuf` callee at `0x470E40`. All instruction and
xref pages are complete. Ghidra recognizes the nonlocking ungetc implementation;
the pinned SDK's existing `ungetc(int,FILE*)` declaration is reused. The inventory
label `_ungetc` previously carried COFF decoration; its C name is explicitly
recorded as `ungetc`, producing COFF `_ungetc`.

The independent original-code inventory scan in
`build/crt-ungetc-callers-next.json` finds one direct caller: the24-byte
`__un_inc` helper at RVA `0x708E0`, calling at VA `0x4708EF` after its own EOF
check. Its complete caller context is retained. Current xref/inventory coverage
does not prove absence of indirect calls or uninventoried code. There are no new
global address correspondences, persistent storage or layout changes. Every FILE
and low-IO layout assertion in `crt_stdio.h` remains intact.

## Reconstructed behavior and matching

The first argument's EOF value is checked before any stream access. Thus EOF
with an invalid stream pointer still returns EOF without touching memory. Other
characters require read mode, or update mode without the write bit; the read bit
has priority even when the write bit is also present. Missing buffer storage uses
the actual source-built `_getbuf`, including real allocation/new-handler behavior.

When the pointer equals the base, any nonzero count fails, including negative
counts. A zero count advances the pointer once to permit the first pushback.
String-backed streams decrement the pointer and compare the existing byte with
the low byte of the character. A mismatch restores the pointer and returns EOF;
they never overwrite the string. Ordinary streams decrement the pointer and write
the low byte. Success increments the32-bit count with original wrap, clears EOF,
sets read mode, and returns `character & 255`. No added errno assignment or
modern stream validation replaces these paths.

The typed C uses a volatile FILE view for the count update and following flag
read, then two explicit cached flag stores. These express the observed order:
count increment, flag read, cleared-EOF store, read-mode store. The initial
natural C candidate was141 bytes. The positive outer guard and integer return
mask reproduce the original shared failure exit and136-byte extent; the ordered
count/flag access recovers the final four differing scheduling bytes. No assembly,
instruction emission, padding, borrowed ranges or comparison changes are used.
Rejected candidates are retained in the focused comparison/trial artifacts.

The first candidate appended the new routine to `crt_stdio`, but full object
auditing detected code-generation changes in pre-existing differing functions.
That candidate was rejected. Keeping this new definition in its own whole unit
preserves the existing stdio source and runtime material, without extracting any
previous production function. The supplemental header reuses the existing SDK
interface and FILE assertions; the private `_getbuf` declaration is source-local.

Final focused manifest:
`build/matching/bd7e7faba76345dd9ae3b4f46418ece0/build.json`.
Its complete pushback/stdio/heap comparison has51 matches and17 differences, preserving
all50 established matches in those two units. New `ungetc` matches all136 bytes
with verified `_getbuf` relocation. Original SHA-256:
`fea537bc1f7953ab7efd20ae6a54aee176db25403194275abe456e486fbd7c9b`.

## Component execution and remaining scope

The focused build's `crt-ungetc-component-audit.json` binds all three actual complete
production objects. Pushback object SHA-256:
`6676d37ba6679bc585e552e274ad1bab2cf800562de1f18882b6e5699b31cf9d`.
18,450 paired original/source cases pass, including1,656 fault pairs,2,637
read-only buffer cases,2,560 allocator calls and1,280 allocation-failure fallbacks.
The fixture executes actual `ungetc`, `_getbuf`, `malloc`, allocation/new-handler
loop, raw allocation and NULL-new-handler helpers. Only the genuine Win32
`HeapAlloc` boundary is modeled: it checks the original heap handle, zero flags
and4096-byte size, then returns a deterministic arena or NULL using stdcall cleanup.
No production helper or instruction bytes are substituted. The fixture varies the small-block
threshold between its original initialized480 and a selected1016 value, both
below every4096-byte request; that untaken branch is explicitly guarded in the
fixture.

Cases cover all low-byte flag combinations with high flag patterns, signed and
wide character arguments, matching/mismatching string bytes, base/pointer/count
states, extreme count wrap, invalid stream/buffer pointers, allocation outcomes
and new-mode settings. Comparisons include return value, the entire FILE/buffer/
heap arena, ordered writes, actual helper arguments, activity counter, unchanged
errno/doserrno, saved registers, stack cleanup and x87 state. Fault kind/address/
width and partial writes agree. EOF's no-read behavior is independently asserted.
This is emulation with one explicit OS boundary, not native ungetc/full-runtime
or executable-equality certification.

Full workflow completion and the actual-index rebuild protect all388 previous
matches. Fresh object audits require all86 prior units/848 definitions, including all58
old stdio definitions, and all existing initialized/BSS storage and references to
remain unchanged. The163-test suite, fidelity/DB audits, export and whitespace
checks accompany the commit. SQLite, SQL, inventory, Markdown and both dashboards
are regenerated from real reports. Production linking uses all87 complete code
units plus existing code-free SEH metadata and eight authenticated import libraries;
missing definitions and original link/data layout remain unfinished.

## Independent work that remains different or blocked by dependencies

Before this file batch, `__get_fname` (RVA `0x754F0`) and `__umatherr`
(`0x75410`) were inspected with authenticated instructions and all five direct
call sites. The nine successful identity-first Ghidra requests are retained in
`build/crt-math-error-schedule-next-ghidra.json`; independent instructions/callers
are in the matching `schedule-before` and `schedule-callers` artifacts. Their
38/174-byte extents still differ by five/eleven instruction/operand bytes.
69 complete-unit trials of scalar/word record copies, pinned SDK record typing,
loop/return forms, register hints and CPU candidates found no additional match.
The `/G5` whole-unit candidate regressed old matches and was rejected. All source,
SDK-type and compiler-profile changes from these trials were restored; the
original math-error module and matching configuration are unchanged. Reports are
`build/crt-math-error-schedule-trials-next.json`,
`build/crt-math-error-sdk-trials-next.json`,
`build/crt-math-error-cpu-trials-next.json` and
`build/crt-get-fname-flow-trials-next.json`. These remain unfinished reconstruction.

The68-byte `sscanf` candidate at RVA `0x6A800` calls the still-unreconstructed
3225-byte `__input` at RVA `0x6FBD0`. Its original body was inspected; no fake
scanner implementation or production wrapper was added merely to satisfy linking.
The two existing discontiguous comparison blockers and whole-image certification
remain open independently of this new relocation-aware function match.
