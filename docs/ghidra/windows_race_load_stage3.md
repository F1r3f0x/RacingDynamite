# Windows Authentic Race: Race_LoadStage3 (Stage 3 Race Initialization & Audio / Multiplayer Setup)

Target: `Ignition/Ignition/IGN_WIN.EXE`
Preferred base VA: `0x00400000`

## Final loading phase in C

[Race_LoadStage3](../../decomp/src/race.c) prepares the cyclic scenery
before loading the spline. It clears 44 control words after the 75 percent
update. The [state reset](windows_race_setup_native_matching.md#race-reset-in-c)
runs between 81 and 84 percent. The surface grid uses the same 52-byte path
buffer passed to the formatter, with the spatial object base read **after**
formatting. A grid error return still leads to 100 percent and screen setup.
The game publishes the notification pointer and adds 600 to the byte count
even when the allocator returns null, then calls the fatal handler.

Multiplayer mode 2 selects phase 4 and clears both halves of the second
timer. All other tested modes select phase 2 and clear 23 model slots.
The loader reads the phase again before resetting four network fields.
Only phase 4 probes for CD media. The flag must equal one to initialize
the tracks and request playback, using the track number after initialization.
The loader discards the returned delta before resetting racer timing.

[The comparison](../../tests/race_phase/stage_cases.py) checks progress,
calls, arguments, shared reads and writes and x87 stack balance with controlled
callees. Its fatal handler can return. The [native dispatcher fixture](../../tests/race_phase/stage.c)
checks prepared keyframes and the spline order at a deliberate missing-racer
read. It stops there. The tests do not establish CD playback quality, actual
out-of-memory cleanup or the result of overflowing the path buffer.
The disassembly and earlier reconstruction work below describe the original
and the historical matching process.

## 1. Binary Provenance & Extents

The authentic standard Windows release PE executable contains the Stage 3 race subsystem initialization routine in `.text`:

| Function | RVA / VA | Size | FPO Record | SHA-256 Digest |
|---|---|---:|---|---|
| `Race_LoadStage3` | `0x18C40` / `0x00418C40` | 386 bytes | `(386, 13, 0, 260)` | `62bda8d486aa464ff4e2fe36eaf1f21036acfe9c9fd3298d56d5aea6ed7e9320` |

The routine allocates 52 bytes (`0x34`) of stack frame for a local SRF path buffer, preserves callee-saved register `EDI`, takes 0 arguments (`void`), and returns via standard epilogue `pop edi; add esp, 0x34; ret`.

## 2. Disassembly & Algorithmic Breakdown

```assembly
00418C40:  sub     esp, 0x34
00418C43:  push    edi
00418C44:  call    0x4356d0          ; PosAnim_PrepareKeyframes()
00418C49:  call    0x414e40          ; Race_LoadTrackSplines()
00418C4E:  push    0x4b              ; 75%
00418C50:  call    0x418a60          ; Race_DrawLoadingProgress(75)
00418C55:  add     esp, 4
00418C58:  mov     eax, 0x5531d0
00418C5D:  xor     ecx, ecx
00418C5F:  mov     dword ptr [eax], ecx
00418C61:  add     eax, 0x10
00418C64:  cmp     eax, 0x553280
00418C69:  mov     dword ptr [eax - 0xc], ecx
00418C6C:  mov     dword ptr [eax - 8], ecx
00418C6F:  mov     dword ptr [eax - 4], ecx
00418C72:  jb      0x418c5f          ; Zero 176 bytes at 0x005531D0
00418C74:  call    0x41cd70          ; Race_InitSceneryObjects()
00418C79:  push    0x4e              ; 78%
00418C7B:  call    0x418a60          ; Race_DrawLoadingProgress(78)
00418C80:  add     esp, 4
00418C83:  call    0x41e990          ; Race_InitHudAssets()
00418C88:  push    0x51              ; 81%
00418C8A:  call    0x418a60          ; Race_DrawLoadingProgress(81)
00418C8F:  add     esp, 4
00418C92:  call    0x41fe60          ; Race_ResetState()
00418C97:  push    0x54              ; 84%
00418C99:  call    0x418a60          ; Race_DrawLoadingProgress(84)
00418C9E:  add     esp, 4
00418CA1:  call    0x420090          ; Race_InitTrackModelGroups()
00418CA6:  push    0x5a              ; 90%
00418CA8:  call    0x418a60          ; Race_DrawLoadingProgress(90)
00418CAD:  add     esp, 4
00418CB0:  call    0x420240          ; Race_LoadGhostData()
00418CB5:  push    0x5f              ; 95%
00418CB7:  call    0x418a60          ; Race_DrawLoadingProgress(95)
00418CBC:  lea     eax, [esp + 8]
00418CC0:  add     esp, 4
00418CC3:  push    0x552f40          ; g_currentTrackBaseName (track suffix)
00418CC8:  push    0x553790          ; g_currentTrackDir (track prefix)
00418CCD:  push    0x4989fc          ; "LEVELS\\%s%s.SRF"
00418CD2:  push    eax               ; srf_path buffer
00418CD3:  call    0x4695c0          ; sprintf
00418CD8:  lea     ecx, [esp + 0x14]
00418CDC:  add     esp, 0x10
00418CDF:  mov     eax, dword ptr [0x63c5dc] ; g_lisaSpatialObjects
00418CE4:  push    eax
00418CE5:  push    ecx               ; srf_path
00418CE6:  call    0x412670          ; Menu_LoadSpatialGrid
00418CEB:  add     esp, 8
00418CEE:  push    0x64              ; 100%
00418CF0:  call    0x418a60          ; Race_DrawLoadingProgress(100)
00418CF5:  add     esp, 4
00418CF8:  call    0x43dea0          ; Race_ConfigureScreenResolution()
00418CFD:  push    0x258             ; 600 bytes
00418D02:  mov     ecx, dword ptr [0x55307c] ; g_raceMemoryPool
00418D08:  push    ecx
00418D09:  call    0x45afb0          ; Mem_Calloc(g_raceMemoryPool, 600)
00418D0E:  add     esp, 8
00418D11:  mov     dword ptr [0x552f24], eax ; g_pRaceNotifications
00418D16:  add     dword ptr [0x494980], 0x258 ; g_raceMemoryBytesAllocated += 600
00418D20:  test    eax, eax
00418D22:  jne     0x418d29
00418D24:  call    0x446560          ; Mem_FatalOutOfMemory()
00418D29:  xor     eax, eax
00418D2B:  mov     ecx, dword ptr [0x552f10] ; g_MultiplayerMode
00418D31:  mov     dword ptr [0x563c18], eax
00418D36:  mov     dword ptr [0x563d88], eax
00418D3B:  cmp     ecx, 2
00418D3E:  je      0x418d58
00418D40:  mov     edi, 0x63a470     ; g_menuCarModelActiveSlots
00418D45:  mov     ecx, 0x17         ; 23 dwords
00418D4A:  mov     dword ptr [0x552f18], 2 ; g_raceActivePhase = 2
00418D54:  rep stosd dword ptr es:[edi], eax
00418D56:  jmp     0x418d6e
00418D58:  mov     dword ptr [0x552f18], 4 ; g_raceActivePhase = 4
00418D62:  xor     eax, eax
00418D64:  mov     dword ptr [0x552e48], eax ; g_RaceTimer_P2 = 0.0
00418D69:  mov     dword ptr [0x552e4c], eax
00418D6E:  xor     eax, eax
00418D70:  mov     ecx, dword ptr [0x552f18] ; g_raceActivePhase
00418D76:  mov     dword ptr [0x54f97c], eax ; g_gameNetworkEventCode = 0
00418D7B:  mov     dword ptr [0x54f9a8], eax ; g_gameQuittingPlayerIndex = 0
00418D80:  mov     dword ptr [0x5532ac], eax ; g_gameHostQuitFlag = 0
00418D85:  mov     dword ptr [0x563ce4], eax ; g_gameHostRestartFlag = 0
00418D8A:  cmp     ecx, 4
00418D8D:  jne     0x418db1
00418D8F:  call    0x457b50          ; Audio_CheckCDMediaPresent()
00418D94:  mov     eax, dword ptr [0x50ef4c] ; g_cdAudioMediaPresent
00418D99:  cmp     eax, 1
00418D9C:  jne     0x418db1
00418D9E:  call    0x457da0          ; Audio_InitCDTracks()
00418DA3:  mov     eax, dword ptr [0x552e54] ; g_CurrentCdTrackNumber
00418DA8:  push    eax
00418DA9:  call    0x457ed0          ; Audio_PlayCDTrack(g_CurrentCdTrackNumber)
00418DAE:  add     esp, 4
00418DB1:  call    0x420c00          ; Timer_GetDeltaTime()
00418DB6:  fstp    st(0)             ; Discard return value
00418DB8:  call    0x41f8f0          ; Race_ResetRacerTiming()
00418DBD:  pop     edi
00418DBE:  add     esp, 0x34
00418DC1:  ret
```

The function finalizes race loading:
1. Sequentially initializes race assets with percentage updates (75%, 78%, 81%, 84%, 90%, 95%, 100%).
2. Inlines a 176-byte zeroing loop across `0x005531D0..0x00553280`.
3. Loads the track spatial grid file `LEVELS\%s%s.SRF` via `Menu_LoadSpatialGrid`.
4. Configures screen resolution and allocates 600 bytes for `g_pRaceNotifications`.
5. Updates game phase and multiplayer modes: phase 4 + reset timer for mode 2, phase 2 + zero car active slots otherwise.
6. Clears network flags (`g_gameNetworkEventCode`, `g_gameQuittingPlayerIndex`, `g_gameHostQuitFlag`, `g_gameHostRestartFlag`).
7. Starts CD audio track playback if CD media is present and in active phase 4.
8. Calibrates delta timer and calls `Race_ResetRacerTiming`.

## 3. Historical C89 Behavioral Reconstruction (Retired)

```c
/*
 * @original Race_LoadStage3 (IGN_WIN.EXE @ 0x00418C40, race.c)
 * @fidelity EXACT
 */
void Race_LoadStage3(void) {
    char srf_path[52];
    volatile uint32_t *p_clear;
    int32_t i;

    PosAnim_PrepareKeyframes();
    Race_LoadTrackSplines();
    Race_DrawLoadingProgress(75);

    p_clear = (volatile uint32_t *)(void *)g_raceControlCache;
    while ((uintptr_t)p_clear < (uintptr_t)(g_raceControlCache + 176)) {
        p_clear[0] = 0;
        p_clear[1] = 0;
        p_clear[2] = 0;
        p_clear[3] = 0;
        p_clear += 4;
    }

    Race_InitSceneryObjects();
    Race_DrawLoadingProgress(78);
    Race_InitHudAssets();
    Race_DrawLoadingProgress(81);
    Race_ResetState();
    Race_DrawLoadingProgress(84);
    Race_InitTrackModelGroups();
    Race_DrawLoadingProgress(90);
    Race_LoadGhostData();
    Race_DrawLoadingProgress(95);

    sprintf(srf_path, "LEVELS\\%s%s.SRF", g_currentTrackDir, g_currentTrackBaseName);
    Menu_LoadSpatialGrid(srf_path, (int32_t)(uintptr_t)g_lisaSpatialObjects);

    Race_DrawLoadingProgress(100);
    Race_ConfigureScreenResolution();

    g_pRaceNotifications = (RaceNotification *)Mem_Calloc(g_raceMemoryPool, 600);
    g_raceMemoryBytesAllocated += 600;
    if (g_pRaceNotifications == NULL) {
        Mem_FatalOutOfMemory();
    }

    g_lastHotkeyScancode = 0;
    g_raceExitFlag = 0;

    if (g_MultiplayerMode == 2) {
        g_raceActivePhase = 4;
        g_RaceTimer_P2 = 0.0;
    } else {
        g_raceActivePhase = 2;
        for (i = 0; i < 23; i++) {
            g_menuCarModelActiveSlots[i] = 0;
        }
    }

    g_gameNetworkEventCode = 0;
    g_gameQuittingPlayerIndex = 0;
    g_gameHostQuitFlag = 0;
    g_gameHostRestartFlag = 0;

    if (g_raceActivePhase == 4) {
        Audio_CheckCDMediaPresent();
        if (g_cdAudioMediaPresent == 1) {
            Audio_InitCDTracks();
            Audio_PlayCDTrack(g_CurrentCdTrackNumber);
        }
    }

    (void)Timer_GetDeltaTime();
    Race_ResetRacerTiming();
}
```

## 4. Historical Behavioral Evidence (Retired)

- Differential emulation against authentic `IGN_WIN.EXE` in `tools/verify_race.py` across 50 trials.
- Validates the complete 24-call sequence, memory clearing loop, string formatting of SRF paths, memory allocation & fatal out-of-memory error paths, conditional branch execution based on `g_MultiplayerMode` and `g_cdAudioMediaPresent`, and preservation of non-volatile caller registers (`EBX`, `ESI`, `EDI`, `EBP`).

## 5. Historical byte-matching reconstruction

This section supersedes the historical C sketch and behavioral receipts above.
The retired emulation tool and its old receipts are not current verification.
Identity-first Ghidra inspection re-read all386 entry bytes, the16-byte SRF
format,655 bytes of resource-initializer context and the actual incoming call
context. All1121 inspected bytes agree with the authenticated standard Windows
SHA-256 above. The evidence is retained in
`build/race-stage3-native/original-evidence.json`. The actual direct caller is
`Game_StateDispatcher` at VA4172B0, calling Stage3 at VA41738B without arguments.
Its complete2664-byte body was separately authenticated in
`build/race-stage3-native/caller-evidence.json`.

The pinned VC4.2 complete-race C controls emitted397 bytes with the named existing
format,391 with the native increment-before-tail-store clear loop,391 with staged
mode/phase reads, and394 with a cached allocation pointer and the native branch
order (both ordinary and volatile mode views). They retain different publication,
register or live-read schedules. A mixed C-prefix/native-finish control emits388
bytes: touching ESP in inline assembly forces an EBP frame. No flags, headers,
comparison extents or previous matches were relaxed to accept these controls.
Complete translation units, commands and objects are retained in
`build/race-stage3-c-trials`, `build/race-stage3-cached-trials` and
`build/race-stage3-finish-trial`.

The adopted symbolic native schedule emits exactly386 bytes with all48 DIR32/REL32
references resolved from existing authenticated correspondences. The complete
race-owner check covers105 functions and preserves every prior owner match.
Its new result is60 matches,45 differences and no blockers. Native code contains
no copied instruction array, emit directive, padding or guessed address.
The public `void Race_LoadStage3(void)` interface and historical fidelity annotation
remain unchanged. Other complete callees may still differ; no dependency stub or
native game-execution claim is introduced.

The checked private frame is60 bytes: saved EDI at0, the original52-byte path at4,
and return address at56. The function reserves52 bytes and saves EDI, with its
four-byte prologue and native FPO tuple `(0,386,13,0,260)`. EDI is callee-saved.
`race_load_stage3_frame.py` requires the entire matching body before deriving the
frame and checking the original FPO row. Only the validated naked compiler debug
placeholder changes on a link-only object copy; runtime code, symbols and
relocations stay intact. Completion, the actual-index gate and production require
this proof alongside all previous race frames.

Keep the original observable schedule: the cache's first DWORD store precedes
its pointer advance, the other three stores follow the compare; the path pointers
are formed before pending cdecl cleanup; the live spatial-object pointer is read
after formatting; the allocation result is published, accounting wraps by600,
and the original returned EAX is tested. A returning fatal callee continues.
The mode read precedes the two exit-flag stores, and the fresh phase read precedes
the four network-flag stores. The23-DWORD REP STOSD inherits DF; no CLD is added.
The multiplayer timer is cleared with two DWORD stores. The live CD state/track
reads,24 real call sites, discarded ST(0) timer return and unchecked52-byte path
formatting are retained.

### Existing writable format owner

The SRF format at VA4989FC is writable `.data` (`C0000040`), not readonly pooled
literal storage. The existing complete `race_scene_init.c` owner already defines
`char g_sceneSurfaceFormat[]="LEVELS\\%s%s.SRF"`; Stage3 now references that same
array through a checked16-byte extern view. No new data producer or array is added.
The redundant race-owned pooled format disappears. Completion checks the entire
16-byte initializer, permissions, original address, sole physical source owner,
absence of pointer fixups and absence of the retired pooled definition. Production
checks the actual public owner, writable section position, all16 bytes and absence
of pointer relocations. Original absolute placement remains unfinished.

### Private lap-time constant names

The complete-owner change renumbers the two unchanged private binary64 constants
used by `Race_FormatLapTime` at RVA407C0. Its114 instruction bytes are unchanged;
only the DIR32 target names at offsets6 and70 become `$T30064` and `$T30066`.
The original FMUL operands still target VA47A950 (1/60) and VA47A958 (100).
The source definitions retain readonly offsets3456 and3464, zero relocation
addends and exact bytes `111111111111913f` / `0000000000005940`.
Identity-first Ghidra separately authenticated the complete consumer, both numeric
cells and incoming contexts (322 bytes), retained in
`build/race-stage3-native/lap-time-private-evidence.json`.
The fresh complete build has no other references to these private labels. The
obsolete `$T30062` binding is removed and the two current bindings retain the
original numeric addresses. This is authenticated symbol renumbering, not a code
change or an address inferred from a mismatched operand.

Source-function relocation agreement, source-built linked-body retention and
exact executable equality remain separate. Production uses the authorized pinned
default libraries. Full original layout, all remaining differing functions and
native game acceptance remain unfinished.

### Remaining generated numeric names

A full-owner reference audit also found the following private-label changes:

| Consumer | Old name | Current name | Original VA | Source readonly offset | Exact binary64 bytes |
|---|---|---|---|---:|---|
| Standings | `$T30113` | `$T30115` | `47A9B8` |3472|`0000000000406f40`|
| Graphics scene | `$T30156` | `$T30158` | `47A848` |3480|`000000000000e03f`|
| Graphics scene | `$T30157` | `$T30159` | `47A850` |3488|`0000000080996940`|
| Graphics scene | `$T30158` | `$T30160` | `47A858` |3496|`cdcccccccc7a7440`|
| Spatial timer | `$T30231` | `$T30230` | `47A860` |3520|`0000000000005e40`|

These scalar values are respectively250,0.5,204.796875,327.675 and120. Complete
1058/878/680-byte source consumer bodies are unchanged, as are all initializers,
section flags and source offsets. Only the symbolic DIR32 targets change; all
addends remain zero. The fresh complete build has no references to these private
names outside race.c. The original1066/1015/673-byte consumers, complete numeric
cells and incoming contexts were re-read from the authenticated Ghidra program;
all3338 inspected bytes agree with the target. Receipts are retained in
`remaining-private-evidence.json`, `spatial-timer-evidence.json` and
`private-name-proof.json` under `build/race-stage3-native`.

The existing spatial audit correctly stopped workflow completion at its retired
timer name. It now requires the current name with every original check intact:
all13 native/source numeric references, the full32-byte field group, eight-byte
timer, readonly pointer-free source backing and independent linked anchors.
The other private bindings are refreshed from their unchanged original scalar
identities. None of these three consumers is promoted to a function match.
