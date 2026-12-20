# Windows Authentic Race: Race_LoadStage1 (Stage 1 Race Allocation & Subsystem Setup)

Target: `Ignition/Ignition/IGN_WIN.EXE`
Preferred base VA: `0x00400000`

## 1. Binary Provenance & Extents

The authentic standard Windows release PE executable contains the Stage 1 race allocation and initialization routine in `.text`:

| Function | RVA / VA | Size | FPO Record | SHA-256 Digest |
|---|---|---:|---|---|
| `Race_LoadStage1` | `0x18B70` / `0x00418B70` | 108 bytes | `(108, 0, 0, 0)` | `6e7390ff719c639af1262618e6f99f534817bc676c3793128ac1b4a2645ba64a` |

The routine has 0 local variables, takes 0 arguments (`void`), preserves caller registers without standard prologue/epilogue frames, and performs a tail jump to `Race_LoadTrackAssets`.

## 2. Disassembly & Algorithmic Breakdown

```assembly
0x00418b70: mov        eax, dword ptr [0x525e64]       ; g_pGameColorLookup
0x00418b75: push       0                               ; name = NULL
0x00418b77: mov        dword ptr [0x63f2d8], eax       ; g_spriteRenderLookup = g_pGameColorLookup
0x00418b7c: call       0x45ad80                        ; Mem_CreatePool(NULL)
0x00418b81: add        esp, 4
0x00418b84: mov        dword ptr [0x55307c], eax       ; g_raceMemoryPool = pool_id
0x00418b89: push       0x77240                         ; 488000 bytes (surface buffer)
0x00418b8e: push       eax                             ; pool_id
0x00418b8f: call       0x45afb0                        ; Mem_Calloc(pool_id, 0x77240)
0x00418b94: add        esp, 8
0x00418b97: mov        dword ptr [0x563d40], eax       ; g_pGameSurfaceBuffer = eax
0x00418b9c: mov        eax, dword ptr [0x55307c]       ; pool_id
0x00418ba1: nop
0x00418ba2: push       0x344                           ; 836 bytes (players structure)
0x00418ba7: push       eax                             ; pool_id
0x00418ba8: call       0x45afb0                        ; Mem_Calloc(pool_id, 0x344)
0x00418bad: add        esp, 8
0x00418bb0: mov        dword ptr [0x552ffc], eax       ; g_pGamePlayers = eax
0x00418bb5: add        dword ptr [0x494980], 0x344     ; g_raceMemoryBytesAllocated += 0x344
0x00418bbf: test       eax, eax
0x00418bc1: jne        0x418bc8
0x00418bc3: call       0x446560                        ; Mem_FatalOutOfMemory()
0x00418bc8: mov        dword ptr [0x55306c], 0         ; g_IsSplitScreen = 0
0x00418bd2: call       0x419260                        ; Race_LoadSavedSettings()
0x00418bd7: jmp        0x418dd0                        ; Race_LoadTrackAssets()
```

### Steps:
1. Copy color lookup buffer pointer `g_pGameColorLookup` (`0x00525E64`) into `g_spriteRenderLookup` (`0x0063F2D8`).
2. Create dedicated stage memory pool via `Mem_CreatePool(NULL)` (`0x0045AD80`) and store pool ID into `g_raceMemoryPool` (`0x0055307C`).
3. Allocate 0x77240 (488,000) bytes from this pool via `Mem_Calloc` (`0x0045AFB0`) and save pointer into `g_pGameSurfaceBuffer` (`0x00563D40`).
4. Allocate 0x344 (836) bytes for players array from this pool via `Mem_Calloc` and save pointer into `g_pGamePlayers` (`0x00552FFC`).
5. Increment allocation accumulator `g_raceMemoryBytesAllocated` (`0x00494980`) by `0x344`.
6. Validate `g_pGamePlayers`: if allocation failed (NULL pointer), trigger `Mem_FatalOutOfMemory()` (`0x00446560`).
7. Reset `g_IsSplitScreen` (`0x0055306C`) to 0 (single screen mode default).
8. Invoke initialization helper `Race_LoadSavedSettings()` (`0x00419260`).

The saved-settings initializer and its track-name child are now reconstructed;
their authenticated extents and differential coverage are documented in
[Windows race saved-settings load](windows_race_saved_settings.md).
The following track-asset parent is documented in
[Windows race track asset loader](windows_race_track_assets.md); its own
unresolved children remain separate work.
9. Tail call `Race_LoadTrackAssets()` (`0x00418DD0`).

## Pinned compiler comparison

The direct call at VA 4173E0 in the 2,664-byte game loop enters the complete
108-byte allocation routine. Identity-first Ghidra reads and independent PE
decoding confirm the caller and entry hashes. The first surface allocation
consumes the pool ID returned in EAX. The second allocation reloads the
published pool ID. The original tests the returned player pointer after
publishing it and incrementing the allocation counter.

## Reviewed pool setup

The surface request is 488,000 bytes (0x77240). Its result is published
without a null check here. The player request uses the pool ID read back
after that call. The loader publishes its result and adds 836 bytes to the
32-bit counter before testing for allocation failure. It clears split mode
before reading settings, which can set it again.

The [allocation comparison](../../tests/race_loading/loading.py) checks both
failure positions, wrapping totals, a changed pool and calls through the track
loader boundary. The [native driver](../../tests/race_loading/caller.c) enters
through Game_StateDispatcher, then checks the real pool at the missing-settings
exit. The controlled fatal handler can return in the comparison. That does
not establish recovery in a running game. Concurrent counter writers and
loading malformed settings are outside this check.

## Historical compiler schedule

The retired hybrid version used inline assembly for the increment. The
current C port uses unsigned arithmetic and volatile access to preserve
the observed read and write, with no guarantee of atomicity.

The previous complete race unit emitted 120 bytes. Keeping the returned values
in C locals recovered their register lifetimes and produced 116 bytes. At VA
418BB5 the original performs one DWORD memory ADD. VC4.2 splits the volatile C
update into a load, register ADD and store. The inline ADD retains the original
read-modify-write operation and wrapping arithmetic. The compiler emits the
remaining code, including the NOP after the second pool-ID load and the tail jump.

The two new locals also renumber the lap formatter's private numeric labels.
Its original FMUL address fields at entry offsets 6 and 70 name 47A950 and
47A958. Both complete race objects place the corresponding binary64 values
at offsets 7680 and 7688 in the same readonly section. The labels change from
`$T30053` and `$T30055` to `$T30055` and `$T30057`. A scan of the other
121 complete owners found no relocations to those three names. The formatter
and both constant values retain their original addresses in the comparison.
