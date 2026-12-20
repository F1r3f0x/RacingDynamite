# Windows Authentic Race: Race_LoadStage2 (Stage 2 Race Subsystem Initialization & Progress Tracking)

Target: `Ignition/Ignition/IGN_WIN.EXE`
Preferred base VA: `0x00400000`

## 1. Binary Provenance & Extents

The authentic standard Windows release PE executable contains the Stage 2 race subsystem initialization routine in `.text`:

| Function | RVA / VA | Size | FPO Record | SHA-256 Digest |
|---|---|---:|---|---|
| `Race_LoadStage2` | `0x18BE0` / `0x00418BE0` | 96 bytes | `(96, 0, 0, 0)` | `0e262c486030b369fec444623715996f812baa919ef15c119f30bde95d145ead` |

The routine has 0 local variables, takes 0 arguments (`void`), preserves caller registers without standard frame setup, and returns with `ret`.

## 2. Disassembly & Algorithmic Breakdown

```assembly
0x00418be0: call    0x41b360          ; Race_InitTrackSegments()
0x00418be5: call    0x416250          ; Race_BuildRoadSequence()
0x00418bea: push    0x22              ; 34%
0x00418bec: call    0x418a60          ; Race_DrawLoadingProgress(34)
0x00418bf1: add     esp, 4
0x00418bf4: call    0x41b400          ; Race_InitTransparencyTable()
0x00418bf9: push    0x28              ; 40%
0x00418bfb: call    0x418a60          ; Race_DrawLoadingProgress(40)
0x00418c00: add     esp, 4
0x00418c03: call    0x41d190          ; Race_SetupVehicles()
0x00418c08: push    0x2e              ; 46%
0x00418c0a: call    0x418a60          ; Race_DrawLoadingProgress(46)
0x00418c0f: add     esp, 4
0x00418c12: call    0x41e740          ; Race_InitVehicleConfigs()
0x00418c17: push    0x34              ; 52%
0x00418c19: call    0x418a60          ; Race_DrawLoadingProgress(52)
0x00418c1e: add     esp, 4
0x00418c21: call    0x41f9b0          ; Race_InitSoundSystem()
0x00418c26: push    0x3c              ; 60%
0x00418c28: call    0x418a60          ; Race_DrawLoadingProgress(60)
0x00418c2d: add     esp, 4
0x00418c30: call    0x41b470          ; Race_InitSceneAndCars()
0x00418c35: push    0x46              ; 70%
0x00418c37: call    0x418a60          ; Race_DrawLoadingProgress(70)
0x00418c3c: add     esp, 4
0x00418c3f: ret
```

The function orchestrates stage 2 race loading by sequentially initializing race subsystems and reporting incremental percentage progress (34%, 40%, 46%, 52%, 60%, 70%) to the loading progress display renderer at RVA `0x18A60`.

## 3. C89 Faithful Reconstruction

```c
/*
 * @original Race_LoadStage2 (IGN_WIN.EXE @ 0x00418BE0, race.c)
 * @fidelity EXACT
 */
void Race_LoadStage2(void) {
    Race_InitTrackSegments();
    Race_BuildRoadSequence();
    Race_DrawLoadingProgress(34);
    Race_InitTransparencyTable();
    Race_DrawLoadingProgress(40);
    Race_SetupVehicles();
    Race_DrawLoadingProgress(46);
    Race_InitVehicleConfigs();
    Race_DrawLoadingProgress(52);
    Race_InitSoundSystem();
    Race_DrawLoadingProgress(60);
    Race_InitSceneAndCars();
    Race_DrawLoadingProgress(70);
}
```

## 4. Verification Evidence

- Differential emulation against authentic `IGN_WIN.EXE` in `tools/verify_race.py` across 50 trials.
- Validates that all callees are invoked with the exact progress percentages and register preservation rules (`EBX`, `ESI`, `EDI`, `EBP`).
