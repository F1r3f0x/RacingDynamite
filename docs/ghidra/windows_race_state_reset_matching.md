# Windows race-state initialization

Owner race_state_reset: sub_0041FE60, RVA1fe60, complete556-byte FPO extent.
Original source filename unknown. Authenticated IGN_WIN.EXE SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Complete original routine SHA256:
1c1a75ab9973675ad85deb102ead2ca893f2b605c13db0eea11acc31b1687afe.

## Original routine and shared identities

Read-only build/race-state-reset-next-ghidra.json authenticates program identity
before complete metadata, instructions, decompilation and caller inspection.
Original418c92 calls41fe60 from the source-backed Race_LoadStage3. No arguments,
unadjusted RET, original saved EBX/ESI/EDI. The only actual callees are
Mem_Calloc45afb0 (41ffcb) and Mem_FatalOutOfMemory446560 (41fff1).
The complete556-byte range, including the original NOP and both final branches,
is retained. No code region, instruction or comparison is omitted.

The routine uses31 existing canonical object views and22 newly recovered raw
DWORD/array views. Existing doubles retain their named types and backing, but
explicit volatile DWORD views express partial and interleaved stores. In
particular RaceTimer54f980's low word is cleared early and its high word becomes
BFF00000 much later. Sub-tick and camera-accumulator halves are interleaved with
other stores. Assigning binary64 zeros instead would change those publications.
No FP instructions, assembly exception or copied instruction data is introduced.

The packed game settings DWORD at639493 is the EXISTING platform-owned
GameSavedSettings6393a0 field unknown_4bf673 at offsetF3. Its verified packed
type/offset assertion is reused. Do not replace this four-byte test with a byte
flag or duplicate that settings word. Original settings/joystick data queries
are retained in build/race-state-reset-data-next-ghidra.json.

The last writes4ba9f4/4baa38 are existing joystick enabled fields, not independent
flags: base4ba9f0,68-byte device stride, member offset4. Reuse the actual
JoystickDeviceState[2] and preserve all other136-byte-array contents. Compile-time
stride/member assertions remain. Read player kind at552ffc pointer+8; only1/3
allows reloading the pointer and reading kind at+54. Compute the complete
condition BEFORE publishing device0.enabled=1 and device1.enabled=result. Invalid
player faults retain all earlier state writes and leave joystick fields untouched.

## Control flow and retained bugs

Preserve the initial store sequence, signed game-mode/racer tests and cached
track publication. Mode0/settings DWORD0/positive count clears that many DWORDs
starting563d00. Use a counted DWORD loop, with NO bounds check. Replacing it with
memset(count*4) would wrap the byte count for large positive counts, unlike the
original REP STOSD count. Fixed eight-DWORD clears at6036f0/553010 remain32 bytes.

Publish the pre-allocation racer count to527f24. Mode2 reads pool55307c, clears
5530b8 and552f54, allocates49d40 bytes, publishes563d7c and increments494980 with
DWORD wrap even for a failed allocation. Test the published pointer and invoke
the real fatal child on NULL. Re-read mode afterward, including the original
fallthrough if that child unexpectedly returns. Mode3 clears5db038 before reading
racer count and publishing count-minus1 at54f9d0; other modes publish zero then
clear5db038. No negative-count repair is added. Finally write100 to each of the
two ten-DWORD timer rows at6192a0, preserving their interleaved order.

The32-byte saved-position source view at563d00 ends before the separately owned
cinematic cell563d20. This is a source VIEW, not a proven historical capacity or
an added bound. Positive counts beyond this view and their cross-object adjacency
remain unqualified until original production layout/backing is recovered. The
20-word HUD timer view is directly bounded by the original ten paired stores
and the source counter/other existing object6192f0 immediately after it. Remaining
raw fields retain neutral names; their physical meanings are not invented.

## Address and zero-fill evidence

Of53 object views,8 retain existing bindings and45 get new correspondences.
Every new binding follows complete original memory operands, actual COFF
ownership and typed member/addend evidence. The two aggregate roots just
described are derived from their verified offsets, not guessed addresses.
All53 initial extents agree with actual owning zero definitions/COMMON extents
and authenticated original memory. No existing backing is redefined.

| Current symbol | Original VA | Bytes | Production owner |
| --- | --- | --- | --- |
| g_variable553280 | 00553280 | 4 | game_state |
| g_variable553070 | 00553070 | 4 | game_state |
| g_PlayerCarChoice | 005530a8 | 4 | race |
| g_raceOrderingElapsedTime5285D8 | 005285d8 | 8 | race |
| g_CurrentTrackIndex | 00552fc4 | 4 | menu |
| g_subTickAccumulator54F9A0 | 0054f9a0 | 8 | game_state |
| g_leaderVehicle4949A4 | 004949a4 | 4 | race |
| g_racePaused | 00494990 | 4 | race |
| g_pauseMenuSelection | 00563c04 | 4 | race |
| g_gameNetworkEventCode | 0054f97c | 4 | platform |
| g_IsAttractDemoMode | 005daff0 | 4 | race |
| g_ConfirmationPromptType | 00601674 | 4 | race |
| g_cameraTickAccumulator563BD0 | 00563bd0 | 8 | game_state |
| g_cameraTickTimeElapsed563D48 | 00563d48 | 8 | game_state |
| g_gameMode527F6C | 00527f6c | 4 | race |
| g_gameSavedSettings | 006393a0 | 1431 | platform |
| g_NumRacers | 006192f0 | 4 | menu |
| g_gamePlayerQuitFlags | 006036f0 | 32 | platform |
| g_variable5530B8 | 005530b8 | 4 | game_state |
| g_raceOrderingTrackIndex552F54 | 00552f54 | 4 | race |
| g_pRaceOrderingTrackRecords563D7C | 00563d7c | 4 | race |
| g_pGamePlayers | 00552ffc | 4 | platform |
| g_joystickDevices | 004ba9f0 | 136 | joystick |
| g_resetShake527F40 | 00527f40 | 8 | race_state_reset |
| g_resetTrack619310 | 00619310 | 4 | race_state_reset |
| g_resetBeep563C38 | 00563c38 | 4 | race_state_reset |
| g_resetWord5285D0 | 005285d0 | 4 | race_state_reset |
| g_resetWords54F948 | 0054f948 | 8 | race_state_reset |
| g_resetWord5DB03C | 005db03c | 4 | race_state_reset |
| g_resetHudPhase552F68 | 00552f68 | 8 | race_state_reset |
| g_resetWord563CE0 | 00563ce0 | 4 | race_state_reset |
| g_resetWord5531B8 | 005531b8 | 4 | race_state_reset |
| g_resetWord54F988 | 0054f988 | 4 | race_state_reset |
| g_resetWord525E2C | 00525e2c | 4 | race_state_reset |
| g_resetFinish5531C0 | 005531c0 | 8 | race_state_reset |
| g_resetWord563C64 | 00563c64 | 4 | race_state_reset |
| g_resetMusicVolume552F4C | 00552f4c | 4 | race_state_reset |
| g_resetWord54F978 | 0054f978 | 4 | race_state_reset |
| g_resetSavedPositions563D00 | 00563d00 | 32 | race_state_reset |
| g_resetPlayerWords553010 | 00553010 | 32 | race_state_reset |
| g_resetWord563D44 | 00563d44 | 4 | race_state_reset |
| g_resetEliminationCount527F24 | 00527f24 | 4 | race_state_reset |
| g_resetRacePosition54F9D0 | 0054f9d0 | 4 | race_state_reset |
| g_resetTurbo5DB038 | 005db038 | 4 | race_state_reset |
| g_resetHudTimers6192A0 | 006192a0 | 80 | race_state_reset |

All22 newly owned views (236 logical bytes) lie wholly beyond the original .data
raw payload, in its loader-zero virtual tail. Final complete-TU build
0b9b1a851d8640199d41601da721609f represents each with a tentative COMMON
definition of its actual logical size, without initialized file payload. The
initial explicit-zero trial emitted a248-byte initialized section; that form
was discarded after checking the original section bounds. Complete instruction
bytes/references are identical between those storage trials. No logical extent
is reduced and no file/header bytes are synthesized as data or code.

This recovers source zero-fill intent, not original COMMON ordering, alignments,
whole executable data placement or malformed cross-object adjacency. Original
source names/TU layout are unknown. No opcode byte strings, padding directives,
new CRT/default libraries or replacement service bodies are used in production.

## Fresh comparison and component evidence

Final complete object SHA256:
0ac361e8a59d67286bd92f17bff4403c9a985e02972a51c78f801b24684ac238.
The routine emits568 versus556 original bytes: still DIFFERENT. Register choices,
conditional-clear implementation and nonaliasing global-read scheduling remain
unreconstructed; no byte match or full volatile/concurrent history is claimed.
All70 prior complete units/798 code definitions must retain their entire runtime
code/data/COMMON extents, and all341 matches must survive full/staged comparison.

build/race-state-reset-component/1fe859168dff4115b710595108d32347 retains364
original/compiled component pairs and5629 checks using actual complete source
COFF bytes and actual data/COMMON definition locations. All53 object views,
modeled allocation/player buffers, service arguments/order, ordered CALLER
WRITES, player faults and normal-return saved registers/stack/DF/x87 control
agree. An independent state oracle checks delayed minus1, cached track,
minus1 shake words, music100, fixed/conditional clears, paired timer writes,
live post-callback mode/count and exact32-bit joystick decisions.

Mem_Calloc and Mem_FatalOutOfMemory are EXPLICIT MODELED BOUNDARIES. Sixty
allocation paths include15 stopped fatal entries and15 HYPOTHETICAL returning-
fatal perturbations; the latter do not claim the real terminal child returns.
Callbacks also mutate mode/count/player publication, checking subsequent reloads.
Four guarded player-fault pairs cover NULL/unmapped/short records. Six conditional
clears exercise the source view; racer inputs include INT_MIN, negative, zero,
positive6/8, and count-minus1 wrap. Settings includes upper-byte-only nonzero
DWORDs; player kind101h does not equal1. No native heap or termination is executed.

Limits: larger-count adjacency, nonaliasing read scheduling, concurrent/private
history, inactive section relocations, actual heap/fatal/native game, complete
production linking/layout and executable equality remain unfinished. Complete
fresh/staged objects must equal the actually tested material. SQLite and both
dashboards are regenerated from the same full comparison snapshot.
