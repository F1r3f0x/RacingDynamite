# Compiler-generated native state initializer

Baseline4480c58c has733 relocation-aware matches and70 differences, with334
C/C++-only,21 hybrid and378 assembly-backed matches. Game_InitState184C0/60
now uses a C do-loop in the same complete platform owner, under the unchanged
G5 profile and C frontend. Historical language and original source boundary remain
unknown. No new header, storage, symbol correspondence or compiler option is added.

Seven fresh identity-first read-only/discard Ghidra responses authenticate the
complete60-byte original, both complete media callees and callers41729F/4183DB.
Evidence: build/platform-init-state-g5-current-context/original-evidence.json,
SHA256ef414ea3922b5ef5996e276bbfb3859b298233bda1ce41eb80409b3a8f495683.
Original body SHA256
e1dc62b410b9864791e22d06c66fcc1bfed21de5c207ef533f2ab615c09b517f.
Independent original FPO is(0x184C0,60,0,0,0), matching the natural source frame.
Caller instruction windows were decoded from their authenticated full entries;
raw memory windows alone do not establish instruction boundaries.

Thirteen valid complete-owner C/C++ controls test the current profiles and real
payload lifetimes. The first C/G5 for-loop emits61 bytes: EAX holds the offset
and ECX the word, making the camera store one byte longer. G3 emits60 bytes with30
differences. An explicit load, offset increment and volatile camera store in a
do-loop keeps the real payload local live across the increment. This produces
the original EAX payload/ECX offset and every instruction/reference in the60-byte extent.
Other payload-local and C++ forms remain different; no original-assembly or
historical-language claim follows from those failures.

The existing sizeof-derived WORD/FIRST/END constants remain used. Both CD-table
word reads and both camera overwrites, including the first overwritten value,
are retained. The exact1 media test, ignored callee results, flag/main-state1
store order, return1, ECX16 and final comparison flags remain. No unused declaration,
assembly barrier, padding or extra helper forces the result.

Complete-owner proof retains every instruction/data byte, public identity and raw
frame. Two WindowProc local labels are renamed at relocation sites33/400; their
owning COMDAT, kinds and target offsets388/359 are unchanged. They require no
new global address binding. Its408-byte body remains different from its original
400-byte extent; no range is trimmed. The old assembly reference remains in Git.

Calibration retains all23 earlier cases and adds this24th case across the same14
owners. The bounded corpus accepts24 qualified cases and rejects25; fingerprints,
complete extents, source forms and every earlier comparison remain mandatory.
Focused production comparison, fresh calibration, full preservation/completion,
required tests, audits/exports, production link, clean reproduction, fresh Wine
smoke and normal actual-index/commit gates qualify adoption. Literal executable
equality, original absolute layout and native Windows certification remain open.

## Historical discovery and assembly reference

The following records describe the earlier assembly adoption and its old scope.
Their implementations and modeled behavioral receipts remain historical. The
current source is the compiler-generated C body described above.

### Windows game-state initialization matching

Target standard IGN_WIN.EXE SHA2567665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Owner complete decomp/src/platform.c; original filename unknown. Baseline
dcbb198:734 relocation-aware matches,350 differences,zero blockers. Complete
region Game_InitState184C0/60. Fresh read-only Ghidra identity first, full body,
callee prefixes, shared CD data and original callers are retained in
build/platform-init-state-ghidra.json/-ghidra.log and -preflight.log.

The original calls Audio_CheckCDMediaPresent, reads the live media word to EAX,
and calls Audio_InitCDTracks only for exactly1. Both return values are ignored.
It then uses byte offsets8 and12 into existing CD length storage50F2CC, storing
both words successively into camera state4949E0. Preserve the first overwrite,
even though the second determines the final value. It publishes flag5530DC then
main-state639394 as1 and returns1, retaining ECX16 and final CMP flags.

The old g_gameConfigValues macro is a typed16-byte view of the existing150-word
CD length array, not independent configuration backing. The source now names the
canonical g_cdTrackLengths symbol directly. Constants derive from the existing
word type and GameCdLengthStateView; header types/assertions/qualifiers and all
runtime data/COMMONs remain. No new symbol binding or guessed array is introduced.

Sixteen complete-unit C forms vary the media local/read barrier, register hint
and state-assignment expression. Twelve emit60 bytes and four61; none matches
the complete original register/operand schedule. Retain commands/logs/objects and
strict comparisons in build/platform-init-state-c-trials.json. The documented
symbolic exception preserves the live EAX load, ECX pointer-offset loop and exact
fault/publication order without padding, byte directives, copied instructions,
range trimming, changed comparisons or production replacement callees.

The prior memory/string/math limitations remain unfinished: memmove's embedded
tables/alignment, short cross-COMDAT adapters, substring CMP encoding and the
small-block checker explicit zero stack displacement. Fresh checker inspection
is in build/crt-sbh-check-recovery-ghidra.json/-ghidra.log; no known failed form
is installed and no existing different state becomes a fabricated match. See
windows_crt_sbh_check_matching.md and windows_crt_substring_schedule_matching.md.

Require all734 established matches, full completion, required tests/fidelity/
database/export checks, normal actual-index gate, preservation and fresh link/
layout audits. Paired root execution uses compiled controlled callee-protocol
inputs for media/track refresh. These are explicitly diagnostic test inputs,
never production helpers, real audio execution or native game acceptance. Actual
CD callees remain different and receive no new match claim. Original absolute
layout, other differing/unreviewed functions and exact executable equality remain
unfinished.
