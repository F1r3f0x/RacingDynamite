# CRT timezone initialization guard

Owner crt_calendar; complete production unit decomp/src/crt_calendar.c.
Primary RVA729A0/21 bytes; compiler-affected transition converter RVA72ED0/395
bytes. Baseline1fb3052 has534 relocation-aware matches,494 differences and one
mapping blocker among1029 reconstructed functions; all99 units compile.
Authenticated IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.

Identity-first readonly Ghidra evidence is retained in
build/crt-timezone-guard-ghidra.json/log. The original guard reads counter4BC7C4
into EAX, tests EAX, calls the real timezone setup4729C0 only on zero and then
increments the live counter in memory. Every nonzero value, including negatives,
skips setup and leaves the observed value in EAX. No boolean normalization,
post-call constant assignment, source callee replacement or host CRT is introduced.

The original C and a fresh volatile-view C variant both emit a memory comparison,
leaving EAX unchanged on the already-initialized path. The complete21-byte extent
therefore still differs. Two ordinary/naked assembly experiments reproduce the
full original region; retain the ordinary C definition with its documented small
inline-assembly register exception and compiler-emitted return. No padding,
original instruction bytes, raw encoding or profile/header/data changes are used.
The679-byte real timezone setup and603-byte DST checker remain matched. Existing
calendar, transition and native structure layout assertions remain unchanged.

The converter's C statements stay unchanged but its register allocation changes;
it remains different. Fresh paired original/source guard and real-child checks, converter external-state
comparisons, full workflow, tests/audits/exports and actual-index checks are required.
A native CRT archive fixture remains blocked at application-entry dependencies. Original Win32 game
integration,12 link definitions, LISA mapping and exact executable equality remain
unfinished reconstruction.


The116-case component executes authenticated/source guards with the identical
complete matched timezone child and an identical complete source getenv child:
three actual functions from two complete production units, no successful-child
models. All ordered accesses/faults, registers/EIP/flags, complete stack/global
storage and physical x87 state agree for92 returns and24 memory faults.92
independent EAX-on-return oracles include arbitrary positive/negative initialized
words; this is an observed scratch-register value, not a new C return type.
There are16 real timezone child entries and12 real getenv entries. Eight valid
DF-clear paths reach an explicitly unmapped Win32 API address and fault naturally;
four DF-set cases with an empty environment vector retain the actual source
getenv reverse string scan fault. No CLD, API return model or environment repair
is inserted. The API address is a loader fixture, not an original correspondence.
Prior C differs in112 complete states and92 observed EAX returns. Full post-call
initialization/increment is established by code comparison, not a successful
emulated API or completed native initialization claim.

The unchanged source converter's395-byte compiler output changes register
allocation.108 fresh previous/current cases compare complete functions, ordered
external access/fault prefixes, public/caller storage and normal ABI:96 returns
and12 faults agree. Its private/fault-time registers and original instructions
remain unmatched. The other three calendar bodies/references, all463 source data
initializer bytes (including the two real name-pointer relocations), all headers,
profiles/address maps and the other98 units remain unchanged.

The fresh pinned native experiment compiles its observer and archives every
complete CRT production object, then links with /NODEFAULTLIB and /OPT:REF. Both
direct-object and archive attempts stop at unresolved _Menu_InitModelDataThunk
and _WinMain@16 from the CRT startup dependency. No executable is run and no
candidate native pass is claimed. There are no replacement application callbacks,
forced unresolved link or original-code fallback. Failed link logs and a bound
blocked receipt are retained under build/crt-timezone-guard-native. Full native
calendar validation remains unfinished alongside the12 complete-game link gaps.
