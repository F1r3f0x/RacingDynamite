# Windows CD-audio references and byte-matching recovery

Owner: audio module. The initial preflight declares the CD family RVAs
57b10,57b50,57cf0,57d30,57d60,57da0,57eb0,57ed0,57f10,57f60,57fc0,
57fe0,58040,580a0,580c0,580e0,58160. Shared media/count state additionally
serves platform/race/game-state consumers; the broadened preflight declares all
588 reconstructed functions and 27 TUs. Production layout assertions and strict
comparisons remain intact. Authenticated target SHA-256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.

Project-local Ghidra get_program_info verifies identity before original function
and caller inspection. Complete authenticated PE/FPO instructions independently
supply undefined-project entries and data operand evidence. No original code or
asset is overwritten, and no instruction bytes are copied into source.

## Original CD state and command storage

The MCI response pointer is 0050ef70 with the original return-buffer length 256.
Track count is DWORD 0050f070; start and length arrays are based at 0050f074 and
0050f2cc with scale-four indexing. Their existing 150-entry spans and the response
buffer fit the loader-zeroed .data tail. This does not introduce new track clamps:
original unchecked indices, sentinel writes and malformed-response behavior remain.
Mutable seek and play command bases are 004ba7e0 and 004ba828. Frame formatting
receives seek+16, play+18 and play+30, exactly retaining the actual COFF relocation
addends. Play end is DWORD 004ba7b0, file-initialized zero. Named media-state and
command fields are bound from the corresponding original MOV/CMP/PUSH operands;
byte fields at 0050ef64..69 retain their separate source types and identities.
No buffer capacity is inferred solely from neighboring symbol spacing.

The table below records the new bindings. Every literal's complete bytes including
NUL are checked against its original operand address. Compiler literal names are
recovered from actual complete-TU COFF data definitions; identical mutable track
position commands remain two separate named arrays at distinct original addresses.

| Source COFF symbol | Original VA |
| --- | --- |
| `_g_cdAudioReturnString` | `0x0050ef70` |
| `_g_cdPlayEndFrame` | `0x004ba7b0` |
| `_g_cdSeekCommand` | `0x004ba7e0` |
| `_g_cdPlayCommand` | `0x004ba828` |
| `_g_cdTrackCount` | `0x0050f070` |
| `_g_cdTrackStartFrames` | `0x0050f074` |
| `_g_cdTrackLengths` | `0x0050f2cc` |
| `_g_cdAudioMediaPresent` | `0x0050ef4c` |
| `_g_cdLastLengthRaw` | `0x004ba7b4` |
| `_g_cdTrackPosCommandA` | `0x004ba7b8` |
| `_g_cdTrackPosCommandB` | `0x004ba800` |
| `_g_cdDiscChanged` | `0x0050ef50` |
| `_g_cdCurrentFrame` | `0x0050ef54` |
| `_g_cdTrackElapsedFrames` | `0x0050ef58` |
| `_g_cdCurrentTrack` | `0x0050ef5c` |
| `_g_cdIsPlaying` | `0x0050ef60` |
| `_g_cdTrackElapsedMinutes` | `0x0050ef64` |
| `_g_cdTrackElapsedSeconds` | `0x0050ef65` |
| `_g_cdTrackElapsedFramePart` | `0x0050ef66` |
| `_g_cdTotalMinutes` | `0x0050ef67` |
| `_g_cdTotalSeconds` | `0x0050ef68` |
| `_g_cdTotalFramePart` | `0x0050ef69` |
| `??_C@_07KKLA@playing?$AA@` | `0x004ba850` |
| `??_C@_0BE@FHKF@status?5cdaudio?5mode?$AA@` | `0x004ba858` |
| `??_C@_0N@OBOP@stop?5cdaudio?$AA@` | `0x004ba934` |
| `??_C@_0BJ@MPIM@play?5cdaudio?5to?5XX?3XX?3XX?$AA@` | `0x004ba944` |
| `??_C@_0BM@GPGF@set?5cdaudio?5time?5format?5msf?$AA@` | `0x004ba960` |
| `??_C@_0BJ@KNK@set?5cdaudio?5audio?5all?5on?$AA@` | `0x004ba8dc` |
| `??_C@_0N@JHGD@open?5cdaudio?$AA@` | `0x004ba97c` |
| `??_C@_0O@EFDA@close?5cdaudio?$AA@` | `0x004ba98c` |
| `??_C@_0BG@EHLG@set?5cdaudio?5door?5open?$AA@` | `0x004ba99c` |
| `??_C@_0BK@IOAM@set?5cdaudio?5audio?5all?5off?$AA@` | `0x004ba8f8` |
| `??_C@_0BN@BPKH@status?5cdaudio?5current?5track?$AA@` | `0x004ba86c` |
| `??_C@_0BI@LLFB@status?5cdaudio?5position?$AA@` | `0x004ba88c` |
| `??_C@_0BG@FGIN@status?5cdaudio?5length?$AA@` | `0x004ba8a4` |
| `??_C@_0BN@KGKK@status?5cdaudio?5media?5present?$AA@` | `0x004ba8bc` |
| `??_C@_0CA@CBHN@status?5cdaudio?5number?5of?5tracks?$AA@` | `0x004ba914` |
| `_atoi` | `0x0046a0c0` |
| `__itoa` | `0x00478850` |

## Callers, CRT and compiler evidence

Original complete-range instruction scans record direct CALLs below; indirect
or un-inventoried callers are not claimed absent. Adjacent PUSH/stack cleanup
instructions were inspected in build/audio-cd-callers.json. Ghidra does not define
SeekCDTrack, SeekCDFrame, PlayWholeCD, PlayCDTrackRange, ResumeCD or EjectCD;
those entries use authenticated complete FPO ranges rather than invented xrefs.

- 0x403304: Menu_Tick -> Audio_IsCDPlaying
- 0x403312: Menu_Tick -> Audio_CheckCDMediaPresent
- 0x403321: Menu_Tick -> Audio_InitCDTracks
- 0x40335e: Menu_Tick -> Audio_PlayCDTrack
- 0x4035d6: Menu_Tick -> Audio_SetCDAudioEnabled
- 0x40363a: Menu_Tick -> Audio_CheckCDMediaPresent
- 0x403649: Menu_Tick -> Audio_InitCDTracks
- 0x403686: Menu_Tick -> Audio_PlayCDTrack
- 0x4038f6: Menu_Shutdown -> Audio_StopCD
- 0x417a2e: Game_StateDispatcher -> Audio_IsCDPlaying
- 0x417a3d: Game_StateDispatcher -> Audio_PlayCDTrack
- 0x417b89: Game_StateDispatcher -> Audio_CheckCDMediaPresent
- 0x417b98: Game_StateDispatcher -> Audio_InitCDTracks
- 0x417ba3: Game_StateDispatcher -> Audio_PlayCDTrack
- 0x4180ff: Game_InitResources -> Audio_OpenCD
- 0x418109: Game_InitResources -> Audio_SetCDAudioEnabled
- 0x4184c0: Game_InitState -> Audio_CheckCDMediaPresent
- 0x4184cf: Game_InitState -> Audio_InitCDTracks
- 0x418d8f: Race_LoadStage3 -> Audio_CheckCDMediaPresent
- 0x418d9e: Race_LoadStage3 -> Audio_InitCDTracks
- 0x418da9: Race_LoadStage3 -> Audio_PlayCDTrack
- 0x420891: Race_Teardown -> Audio_StopCD
- 0x420b71: Game_CleanupResources -> Audio_StopCD
- 0x420b7b: Game_CleanupResources -> Audio_CloseCD
- 0x421775: Input_ProcessRaceHotkeys -> Audio_CheckCDMediaPresent
- 0x421786: Input_ProcessRaceHotkeys -> Audio_InitCDTracks
- 0x421837: Input_ProcessRaceHotkeys -> Audio_CheckCDMediaPresent
- 0x421848: Input_ProcessRaceHotkeys -> Audio_InitCDTracks
- 0x4218c5: Input_ProcessRaceHotkeys -> Audio_PlayCDTrack
- 0x43b082: Race_UpdateResultsUi -> Audio_PlayCDTrack
- 0x441c73: Input_PollJoystickControls -> Audio_CheckCDMediaPresent
- 0x441c86: Input_PollJoystickControls -> Audio_InitCDTracks
- 0x441d15: Input_PollJoystickControls -> Audio_CheckCDMediaPresent
- 0x441d28: Input_PollJoystickControls -> Audio_InitCDTracks
- 0x441da5: Input_PollJoystickControls -> Audio_PlayCDTrack
- 0x457bf1: Audio_CheckCDMediaPresent -> Audio_ParseMSFFrames
- 0x457c03: Audio_CheckCDMediaPresent -> Audio_ParseMSFPacked
- 0x457c4e: Audio_CheckCDMediaPresent -> Audio_IsCDPlaying
- 0x457c93: Audio_CheckCDMediaPresent -> Audio_ParseMSFFrames
- 0x457d49: Audio_SeekCDTrack -> Audio_SeekCDFrame
- 0x457dfc: Audio_InitCDTracks -> Audio_ParseMSFFrames
- 0x457e3e: Audio_InitCDTracks -> Audio_ParseMSFFrames
- 0x457ebd: Audio_PlayWholeCD -> Audio_PlayCDFrames
- 0x457ef2: Audio_PlayCDTrack -> Audio_PlayCDFrames
- 0x457f47: Audio_PlayCDTrackRange -> Audio_PlayCDFrames

The original atoi at 0046a0c0 forwards its stack argument to 0046a010.
The original itoa at 00478850 accepts value, destination and radix, handles the
negative decimal flag and returns the destination. Actual COFF decoration is
_atoi and __itoa respectively. Existing _strstr correspondence is retained.

## C recovery and remaining differences

Thirteen of seventeen family routines matched the selected candidate's complete
extents. Ten require only new bindings. The other three are PlayCDTrack (51
bytes), PlayCDTrackRange (72) and ResumeCD (78). Explicit byte offsets retain
original scale-four arithmetic; volatile endpoint reads preserve the observed
load/add order. Resume's inferred 25-byte array copies only the initialized
bytes into its 28-byte aligned frame, leaving three padding bytes untouched.

A separate-call/common-result SetCDAudioEnabled candidate matched all 60 bytes,
but the full build revealed a regression in the previously established
Audio_FreeSampleGroup register allocation. Local declaration and result-name
trials did not recover that established match. The selected narrower candidate
preserves the established group match; enable remains different (60 bytes,
31 differing bytes). The pinned compiler's sensitivity to complete-TU changes
is a concrete dependency, and focused gains do not supersede the full gate.

Track initialization retains live count reads and length-array-relative
addressing. Original start/length bases are exactly 600 bytes apart; the named
Audio_CdTrackTableSpan assertion fixes both array spans. Production data layout
must preserve that authenticated adjacency. The selected candidate emits 269
bytes versus original 267. A later 267-byte candidate with two CMP/branch
encoding differences and a goto trial were discarded with the regressing set.
SeekCDTrack emits 42 bytes with two CMP/branch encoding differences. Media
polling remains 401 bytes versus original 402; live elapsed-state reads retain
original memory accesses but do not yet recover the complete instruction order.
All four different results are unfinished reconstruction.

Preserved behavior includes the contradictory initial parser digit test,
unbounded colon scans, unchecked track-count/sentinel writes, no upper bound
on the final track in range playback, ignored child-seek/play failures, and
end-frame minus one. No addresses, instruction blobs or comparison exceptions
were manufactured. No existing match or layout assertion is removed. Complete
production linking, original data layout, compiler qualification and native
certification remain open; function agreement is not executable equality.

## Complete-unit enable/seek follow-up afterf5c8434

Preflight covers enable57CF0/60, track seek57D30/42, its real frame-seek57D60/49
and formatter581B0/134 closure, and four compiler-context siblings listed below.
Fresh identity-first read-only evidence is retained in
build/audio-cd-complete-ghidra.json: whole original bodies, direct xrefs and
48-byte caller windows authenticate against the unchanged target hash. The
track-seek entry has no Ghidra xrefs; the earlier bounded complete-inventory
caller scan is not converted into an absence-of-indirect-callers claim.

Sixteen complete-production-unit C candidates are retained under
build/audio-cd-{bounds,result,seek-flow}-candidates. Enable's separate-call,
common-local producer matches60 bytes but regresses the previously matched
Audio_PlaySoundRequest579B0 generation-pointer registers. Reusing the consumed
mode parameter for the common MCI result instead recovers all60 bytes without
that regression. This is ordinary C, without a new temporary or public ABI.
Negative or >255 requests still return zero without reading the IAT or calling
MCI; zero selects audio off,1..255 selects on; only an MCI zero result succeeds.
No command, buffer or global definition is changed.

Track-seek C predicate/view trials, positive nested/conjunctive forms and a
negative-goto form retain42 bytes with reversed CMP operands and signed branch
(two instruction bytes); separate negative guards grow to45 bytes. The adopted
exception spells the entire original42-byte routine with mnemonic assembly,
real named globals and the real Audio_SeekCDFrame call. The native signed
track>=1 gate precedes the live track-count comparison, followed by the original
unchecked scale-four start-frame read. Child failure is ignored and valid seeks
return1. No artificial bounds check, copied code, padding, truncation, source
split, compiler-profile change or new address binding is used. The native-seek
candidate receipt is build/audio-cd-native-seek-candidates/result.json.

All prior591 relocation-aware matches are protected by the full rebuild and
actual-index gate. Of71 audio functions,65 existing sibling instruction/reference
tuples are unchanged. The four unchanged-source siblings affected by compiler
context remain different: Audio_InitCDTracks57DA0 emits269 versus267 original,
Audio_SortVoicesByPriority67240 emits371 versus390,
Audio_MixVoiceKernel68EE8 emits569 versus246, and
Audio_MixSampleRow69035 emits482 versus190. They are not new matches or completed
reconstructions. All existing layouts, headers, data/COMMON, address bindings,
function ranges, fingerprints, other100 production units and historical database
rows remain intact. Historical results above are retained, not overwritten.

Fresh paired execution uses both new complete bodies plus the real complete
49-byte frame seek and134-byte formatter from the current production object;
only the MCI API is modeled. It checks full GPR/EIP/flags, ordered accesses and
faults, stack and fixture state, and x87 registers/environment. Independent
oracles cover command choice, signed bounds, wrapped table addressing, original
signed MSF digit arithmetic, ignored child errors and return values. Fault and
API callback-mutation fixtures exercise ordering; this is not a real CD device,
native game, complete mixer validation, original link layout or executable
identity claim. Full comparisons,171 tests, fidelity/history/data/export audits,
fresh production-link diagnostic and the normal staged gate remain required.
