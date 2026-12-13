# Windows Race Lap Timing Updater

## Overview

This document records the authentic binary analysis and C89 reconstruction of `Race_UpdateLapTimes` (`0x004410C0`, RVA `0x410C0`) located in `race.c` of `IGN_WIN.EXE`.

---

## 1. Binary Provenance and Classification

- **Virtual Address**: `0x004410C0` (RVA `0x410C0`)
- **Code Size**: 166 bytes (`0x004410C0` - `0x00441165`, followed by `int 3` alignment padding to `0x00441170`)
- **FPO Data**: `(166, 0, 0, 5133)`
  - Frame pointer omitted, 0 locals, 0 parameters, 4 saved registers (`ebx`, `esi`, `edi`, `ebp`, flags `0x140D`)
- **SHA-256**: `db95c69464957e443cbe9c212c7d337624733cd14464020cddb54ed839dd52a1`
- **Calling Convention**: `cdecl` (void returning, 0 parameters)
- **Signature**: `void Race_UpdateLapTimes(void)`
- **Classification**: `production_code` (per-racer lap elapsed time and race clock tracking)

---

## 2. Global Variable Context and Racer State Layout

The routine updates timing metrics for each active racer in `g_pGameRacerStates`:

| Virtual Address | Symbol Name | Type | Description |
|---|---|---|---|
| `0x006192F0` | `g_NumRacers` | `int32_t` | Active racer count (typically 1 to 8) |
| `0x005DAFFC` | `g_pGameRacerStates` | `uint8_t * volatile` | Base pointer to contiguous array of racer state structures |
| `0x00527F6C` | `g_gameMode527F6C` | `volatile int32_t` | Game mode index (`3` = Time Attack / Practice mode) |
| `0x00553090` | `g_raceTime553090` | `volatile double` | Master race elapsed time in seconds (8-byte IEEE 754 double) |

### Racer State Structure Fields (stride `18,508` bytes / `0x484C` bytes):

| Offset | Type | Field Name | Description |
|---|---|---|---|
| `+0x374` | `int32_t` | `laps_completed` | Completed laps count (compared against 3 to stop timing once race is finished) |
| `+0x3A4` | `double` | `current_race_time` | Total race elapsed time snapshot for this racer |
| `+0x3AC` | `double` | `lap_elapsed_time` | Elapsed duration of current lap (`g_raceTime553090 - lap_start_time`) |
| `+0x3D4` | `double` | `lap_start_time` | Timestamp when current lap started |
| `+0x528` | `int32_t` | `has_quit` | Quit/elimination flag (`0` = actively racing, `1` = quit/eliminated) |

---

## 3. Update order

The signed racer count at VA `0x6192F0` controls the entry check and each loop backedge. The racer index selects a record with stride `0x484C`. In mode 3 the routine reads the quit flag twice through separately loaded racer roots. In other modes a lap count below three skips the first quit check. At three or more laps the routine reads the mode again and skips the racer if the mode is still different from three.

For an eligible racer the routine reads and publishes the high clock word before reading and publishing the low word. It then loads the full binary64 clock onto the x87 stack, reloads the racer root, subtracts that record's start time and stores the elapsed time.

## 4. Disassembly Analysis

```asm
0x004410C0: push     ebx
0x004410C1: xor      edx, edx                   ; i = 0
0x004410C3: push     esi
0x004410C4: mov      eax, dword ptr [0x6192f0]  ; eax = g_NumRacers
0x004410C9: push     edi
0x004410CA: cmp      eax, edx                   ; if (g_NumRacers <= 0)
0x004410CC: push     ebp
0x004410CD: jle      0x441161                   ; return
0x004410D3: xor      ecx, ecx                   ; byte offset = 0
0x004410D5: mov      esi, 3                     ; esi = 3 (lap threshold / Time Attack mode id)
0x004410DA: xor      edi, edi
0x004410DC: mov      eax, dword ptr [0x527f6c]  ; eax = g_gameMode527F6C
0x004410E1: cmp      eax, esi                   ; if (g_gameMode527F6C == 3)
0x004410E3: je       0x4410fc                   ; skip lap count check
0x004410E5: mov      eax, dword ptr [0x5daffc]  ; eax = g_pGameRacerStates
0x004410EA: cmp      dword ptr [eax+ecx+0x374], esi ; if (racer->laps_completed < 3)
0x004410F1: jl       0x44110c                   ; proceed to quit flag check
0x004410F3: mov      eax, dword ptr [0x527f6c]
0x004410F8: cmp      eax, esi
0x004410FA: jne      0x44114e                   ; skip timing update
0x004410FC: mov      eax, dword ptr [0x5daffc]
0x00441101: mov      ebx, dword ptr [eax+ecx+0x528]
0x00441108: test     ebx, ebx                   ; if (racer->has_quit != 0)
0x0044110A: jne      0x44114e                   ; skip timing update
0x0044110C: mov      ebx, dword ptr [0x5daffc]
0x00441112: add      ebx, ecx                   ; ebx = racer pointer
0x00441114: mov      ebp, dword ptr [ebx+0x528]
0x0044111A: test     ebp, ebp                   ; verify racer->has_quit == 0
0x0044111C: jne      0x44114e                   ; skip timing update
0x0044111E: mov      eax, dword ptr [0x553094]  ; high dword of g_raceTime553090
0x00441123: mov      dword ptr [ebx+0x3a8], eax ; racer->current_race_time high dword
0x00441129: mov      ebp, dword ptr [0x553090]  ; low dword of g_raceTime553090
0x0044112F: mov      dword ptr [ebx+0x3a4], ebp ; racer->current_race_time low dword
0x00441135: fld      qword ptr [0x553090]       ; st(0) = g_raceTime553090
0x0044113B: mov      eax, dword ptr [0x5daffc]
0x00441140: add      eax, ecx                   ; eax = racer pointer
0x00441142: fsub     qword ptr [eax+0x3d4]      ; st(0) -= racer->lap_start_time
0x00441148: fstp     qword ptr [eax+0x3ac]      ; racer->lap_elapsed_time = st(0)
0x0044114E: add      ecx, 0x484c                ; advance to next racer structure
0x00441154: inc      edx                        ; i++
0x00441155: cmp      dword ptr [0x6192f0], edx  ; while (g_NumRacers > i)
0x0044115B: jg       0x4410dc
0x00441161: pop      ebp
0x00441162: pop      edi
0x00441163: pop      esi
0x00441164: pop      ebx
0x00441165: ret
```

---

## 5. Complete-unit comparison

The C definition in `decomp/src/race.c` uses an array of records with a checked stride. VC++ 4.2 generates the complete 166-byte procedure. Placing its definition at the end of the translation unit preserves the established x87 input-load order in the easing routine at RVA `0x358E0`. The linker's function order is checked separately.

The same compile renumbers the two static doubles used by `Race_FormatLapTime` at RVA `0x407C0`. Its object instructions and relocation offsets are unchanged. The original DIR32 operands at offsets 6 and 70 point to VAs `0x47A950` and `0x47A958`. The new COFF labels `$T30097` and `$T30099` contain the same eight bytes as each original target, respectively `11 11 11 11 11 11 91 3F` and `00 00 00 00 00 00 59 40`.

## 6. Native observations

The paired Wine probe maps the original and production-linked images separately. It records four racer snapshots and the x87 status word across 4,800 combinations of count, mode, clock, start time and rounding control. Six page-protection cases exercise partial publication. Two guard-page cases switch the live racer root during the first quit-flag read, with the replacement racer either active or finished. The previous reconstruction agrees in the first 4,806 cases and differs from the original in both root-switch cases. The rebuilt routine agrees with the original in all 4,808 cases.

## Wave-batch preservation

Ghidra confirmed all 47 updater instructions and the call from
`Race_UpdateCountdownAndFinish` at VA `0x420dce`. The revised complete
race owner caused VC++ 4.2 to exchange the signed racer-count register
and byte-offset register in the previous C implementation. Variants
that moved the wave and changed the local declarations retained a
different schedule. The updater now spells out the authenticated
operations with the existing checked racer-record fields. It preserves
both live root reloads, the high-before-low clock publication, and
the signed count test. The native FPO row has a thirteen-byte
prologue, four saved registers and no local or argument DWORDs.

The complete owner also renumbers the already matching formatter's
pooled constants to `$T30104` and `$T30106`. Its original HIGHLOW fields
at RVAs `0x407c6` and `0x40806` still identify VAs `0x47a950` and
`0x47a958`. The compiled relocation addends are zero and the eight
binary64 initializer bytes at each site agree with the original.

## Complete C recovery of the lap update

The recovered C loop uses the existing 0x484C-byte racer representation. The comparison at 0x4410EA reads the signed completed-lap count. A driver who has completed three laps reaches a second mode read before the quit tests. Mode three can read the quit flag twice through separately loaded racer roots. The publication sequence reads the master clock's high word and stores it, then reads and stores the low word. It reads the clock a third time as binary64, reloads the racer root, subtracts the stored lap start and publishes the elapsed time. The final subtraction and store can therefore address a different racer allocation from the preceding word stores.

Restoring the historical C source in the complete current race unit recovered all 166 bytes but caused a change in the heading function at RVA 0x29280. The difference was confined to the conditional sum. Both objects emitted FPATAN, the extended subtraction, FCOM and the binary64 spill in the original order. At VA 0x4292A4 the original reloads the stack slot, then adds the full-turn constant from memory. The first recovery loaded the constant and added the stack slot. Reversing the written operands of the sum, qualifying an individual access inside the expression and changing the placement of the heading definition did not preserve both complete functions. A separate C initialization now reads the rounded binary64 phase into a local before the sum. The initial phase remains an ordinary double. Making its earlier calculation volatile would move the rounding boundary.

All 104 emitted functions in the race unit retain their complete instruction bytes. The local jump-table labels in sub_00434190 keep their section-relative addresses. Seven private numeric names used by four race routines change. Their readonly section, offsets, eight-byte values, relocation kinds and zero addends are unchanged. Original operand scans identify the addressed values at 0x47A848, 0x47A850, 0x47A858, 0x47A860, 0x47A950, 0x47A958 and 0x47A9B8. The other 64 game units contribute no conflicting definitions. The lap FPO record now agrees with the original 166-byte extent and saved-register flags 0x140D.

Under pinned VC++ 4.2, the complete C owner matches both functions. Default C++ encounters conflicting math declarations. Loading the SDK's C++ headers first resolves those conflicts; both natural and explicit game C linkage then encounter error C2202 in the existing assembly-backed screen-resolution function. This diagnostic concerns the reconstructed sibling. It does not identify the language of either original function. Mixed C and C++ origins remain possible.

The original and relocated C routines passed 142 normal and 22 guarded lap cases and 180 normal and six guarded heading cases. The lap runs include negative, zero and multiple racer counts, changing mode or racer root, quit-state mutations, and clock mutations between word and x87 reads. Stable cases independently check the raw snapshot and the binary64 elapsed time. Heading inputs include signed zero, infinities, a subnormal, quiet and signaling NaNs, and several x87 control words. The comparison includes ordered accesses, complete mapped pages, fault instruction, general registers, EFLAGS and x87 data, status, tag and control registers. Identity-first Ghidra reads of the full routines, affected private consumers and their caller sites produce SHA-256 `0ff6b582b4a1a192aa1f46f245e881498af84cba647f30a561467986c7edd539`.

The old production link supplied the lap frame from the authenticated manual-frame registry. The complete C object now supplies those same bytes directly. The link verifies its section flags, unique function relocation, size, parameter count, local count, saved registers and prologue length against the original. It consumes the compiler record unchanged. A stale naked-function placeholder now fails verification.

The separate spatial-sound check and race-data check refer to the same private 120.0 at VA 0x47A860. They now share the symbol selected by the exact tuple of readonly offset 3568, native address and binary64 value. Each check still authenticates its own data and consumers.
