# Authentic Windows Game Cleanup Resources (Game_CleanupResources)

## Target Identification

- **Target Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Symbol Name**: `Game_CleanupResources`
- **Virtual Address**: `0x00420B70`
- **RVA**: `0x00020B70`
- **Byte Size**: 130 bytes
- **Routine SHA-256**: `f2025078735e3667dfcde47cb6da7f80639335d9865dbdd8f894ef24566ac291`
- **FPO Record**: `(130, 0, 0, 257)` -> `cbProcSize = 130`, `cdwLocals = 0`, `cdwParams = 0`, `cbProlog = 0`, `cbRegs = 1` (`esi`), `fHasSEH = 0`, `fUseBP = 0`, `cbFrame = 1`.
- **Calling Convention**: `__cdecl` (`void -> int32_t`)
- **Module Ownership**: `platform` (`decomp/src/platform.c`, `decomp/include/platform.h`)

## Authentic Disassembly

```assembly
0x00420B70: push     esi
0x00420B71: call     0x457fc0              ; Audio_StopCD()
0x00420B76: mov      esi, 0x54f960         ; esi = &g_gameSysGfxHandles[0]
0x00420B7B: call     0x4580a0              ; Audio_CloseCD()
0x00420B80: call     0x459d30              ; Joystick_ShutdownDevices()
0x00420B85: call     0x401840              ; Menu_FreeBackground()
0x00420B8A: mov      eax, dword ptr [esi]  ; handle = *esi
0x00420B8C: add      esi, 4                ; esi++
0x00420B8F: push     eax                   ; arg1 = handle
0x00420B90: push     0                     ; arg0 = NULL descriptor
0x00420B92: call     0x456d40              ; Gfx_HandleOpDispatch(NULL, handle)
0x00420B97: add      esp, 8
0x00420B9A: cmp      esi, 0x54f970         ; loop over 4 handles (0x54f960..0x54f970)
0x00420BA0: jb       0x420b8a
0x00420BA2: mov      eax, dword ptr [0x552d84] ; handle = g_gameMouseCursorHandle
0x00420BA7: push     eax                   ; arg1 = handle
0x00420BA8: push     0                     ; arg0 = NULL descriptor
0x00420BAA: call     0x456d40              ; Gfx_HandleOpDispatch(NULL, g_gameMouseCursorHandle)
0x00420BAF: add      esp, 8
0x00420BB2: mov      ecx, dword ptr [0x49498c] ; ecx = g_frameRateSampleCount
0x00420BB8: test     ecx, ecx
0x00420BBA: jne      0x420bc1
0x00420BBC: mov      ecx, 1                ; if (samples == 0) samples = 1;
0x00420BC1: mov      eax, dword ptr [0x494988] ; eax = g_frameRateEstimateSum
0x00420BC6: mov      dword ptr [0x49498c], ecx ; g_frameRateSampleCount = ecx
0x00420BCC: cdq                            ; sign-extend eax into edx:eax
0x00420BCD: idiv     ecx                   ; eax = estimateSum / samples
0x00420BCF: push     eax                   ; arg1 = avg_framerate
0x00420BD0: push     0x499174              ; arg0 = "Ignition has been shutdown normaly. Average framerate:%d\n"
0x00420BD5: call     0x45b5c0              ; Log_Printf(...)
0x00420BDA: add      esp, 8
0x00420BDD: call     0x45b590              ; Log_Shutdown()
0x00420BE2: mov      eax, dword ptr [0x5530e8] ; eax = g_gameMainPoolId
0x00420BE7: push     eax                   ; arg0 = pool_id
0x00420BE8: call     0x45b080              ; Mem_DestroyPool(g_gameMainPoolId)
0x00420BED: add      esp, 4
0x00420BF0: pop      esi
0x00420BF1: ret
```

## Reviewed Windows behavior

[Game_CleanupResources](../../tracking/behavior/0x20b70.json) stops and
closes CD audio. The next call is the three-byte zero-returning
[joystick shutdown stub](../../decomp/src/joystick.c) at 0x459D30.
After releasing the menu background it dispatches the four system
handles in order, then the mouse cursor. It dispatches null handles too.
A callback can change a later slot before the game reads it.

The game substitutes one for a zero sample count. It reads the frame
rate estimate sum and publishes the selected count before signed
division. The extreme case of −2,147,483,648 divided by −1 faults after
the count store and before logging. The spelling `normaly` in the log
message matches the original. After closing the log the game reads
the current main pool ID and returns the pool destruction result.
The outer [Game_ShutdownGame](../../decomp/src/platform.c) returns zero.

The [comparison](../../tests/shutdown/contract.py) records child calls,
arguments, shared accesses and the divide fault. It substitutes a known
return value at child boundaries. The [native caller](../../tests/shutdown/caller.c)
checks dispatch order, a zero count, log shutdown and real pool release.
Its handle callback records releases without allocating graphics resources.
The tests exclude device behavior, arbitrary concurrent changes, exception
resumption and log file failures.
