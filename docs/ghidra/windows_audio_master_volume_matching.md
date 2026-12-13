# Native audio volume and voice-pool C producers

Declared owner remains the complete audio production unit. Source changes affect
Audio_SetMasterVolume57AE0/40 and Audio_InitVoicePool65FD0/88, plus the existing
local-declaration order in matched Audio_FreeSampleBank58CB0/97. No original
range/fingerprint, public ABI, global/callee correspondence, typed allocation,
header assertion or runtime data storage changes. No new assembly, dummy state,
padding, copied instruction payload, stub, comparison or compiler override is
introduced.

Identity-first read-only original bodies and direct callers are retained in
build/audio-master-volume-ghidra.json, audio-volume-pool-ghidra.json and
audio-volume-bank-ghidra.json. All authenticate Windows target SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Existing pool/member/global evidence remains in windows_audio_state_matching.md.

## Complete-unit C recovery

The volume setter accepts signed0..65536 inclusive and rejects only disabled==1;
other disabled values remain accepted. An explicit C result keeps EAX status
separate from ECX requested volume, including status publication before the
master-volume store. Six initial C forms and twelve result-type/name forms are
retained under audio-master-volume-{c,result}-candidates. A locally matching
native candidate also perturbs the bank-free match and is rejected. The final
volume implementation is ordinary C.

The four existing consumed bank-free locals are declared slot, remaining,
cursor, bank. Complete-unit declaration/type/live-binding trials recover the
original ESI-slot/EBP-bank/EBX-cursor/EDI-count allocation and preserve the whole
97-byte match. Its body,128-group traversal, calls, cached bank/slot lifetime
and final slot clear are unchanged. No unused declaration is introduced.
Trials remain under audio-volume-bank-{c,order}-candidates.

The pool initializer advances its existing typed voice pointer explicitly,
while retaining the256-iteration C index and free-stack stores. Six explicit
pointer/count forms and twelve index/type/scope forms are retained under
audio-volume-pool-c-candidates and audio-pool-index-candidates. The final C
producer matches all88 bytes, with EDX pool, ESI voice, ECX free-stack pointer,
EAX count/result and EDI zero. Every sample and next_active member remains
untouched. The active head, free-stack pointers, seven per-voice scalar fields,
free_count256 and default master volume65536 retain their native writes.

## Observed compilation scope

Both new whole extents match, adding128 relocation-aware bytes. The prior bank
match survives. Six unchanged C functions produce different code in the new
whole-unit compiler context; all remain explicitly different:

| RVA | Function | Original bytes | Previous rebuilt | Current rebuilt |
|---|---|---:|---:|---:|
|57B50|Audio_CheckCDMediaPresent|402|401|401|
|57DA0|Audio_InitCDTracks|267|269|269|
|59580|Audio_BuildSampleEnvelope|288|283|283|
|66030|Audio_BuildMixerVolumeTable|106|102|102|
|67240|Audio_SortVoicesByPriority|390|366|371|
|68EE8|Audio_MixVoiceKernel|246|569|569|

Their comparisons are retained without trimming, relabeling or a private-state
parity claim. Every other owner function/reference tuple, all existing matched
functions, runtime data/COMMON objects and the99 other production units must
remain preserved. Full-function counts are not executable or native parity.

## Fresh machine-state checks

Five complete297-byte bodies execute from their own original/source lanes:
volume40, pool88, bank97, group-free53 and sample-free19. The638 cases comprise
324 volume,90 pool and224 bank cases:282 returns,356 memory faults and139
independent normal-result/state oracles. All113 instruction starts in both
lanes are reached. There are324 actual volume,144 pool,224 bank,63 group-free
and93 sample-free entries. Real pool-then-volume chains execute; volume/pool
have no modeled services. Real bank/group/sample closure models only CRT free.
Source execution cannot fall back to original code.

Full instruction-step GPR/EIP/flags, ordered memory/fault, final global/private/
stack/top-page data and x87 registers/environment agree. Boundary volumes,
noncanonical disabled values, state/input/return protection, unaligned pools,
null/guard/wrapped pointers, retained pool members, malformed bank/group links,
free-time root/next mutation and four flag/control-word settings are covered.
Pool/stack aliases retain native saved-register corruption: an independent
memory/restore oracle checks it; the ordinary ABI assertion excludes those
explicit alias cases. No ownership guard or sanitizing behavior is added.
Fresh hashes and coverage are retained as audio-volume-pool-paired.json beside
each checked manifest. Real CRT heap integration, mixer/device/native game
execution and linked-image identity are outside this bounded check.

Completion and the normal actual-index gate still build all100 units, preserve
all587 prior matches and refresh the authoritative SQLite database plus both
dashboards. Expected additions are two function matches, with no new sourced
routine or resolved mapping blocker. The disjoint Lisa mapping, complete link,
original layout and exact executable equality remain unfinished.
