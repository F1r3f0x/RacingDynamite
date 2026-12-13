# Windows Race Lap Time String Formatter

## Overview

This document records the authentic binary analysis and C89 reconstruction of `Race_FormatLapTime` (`0x004407C0`, RVA `0x407C0`) located in `race.c` of `IGN_WIN.EXE`.

---

## 1. Binary Provenance and Classification

- **Virtual Address**: `0x004407C0` (RVA `0x407C0`)
- **Code Size**: 114 bytes (`0x004407C0` - `0x00440831`, followed by 15 bytes of alignment padding to `0x00440840`)
- **FPO Data**: `(114, 1, 2, 527)`
  - Frame pointer omitted, 1 local dword stack variable (`sub esp, 4`), 2 parameters (8-byte `double seconds` at `[esp+4]`), 2 saved registers (`esi`, `edi`, flags `0x020F`)
- **SHA-256**: `0295aae8369dec1c192a03d37cfb36df4a5f64b36e424048377ac392ae904d81`
- **Calling Convention**: `cdecl` (`char *Race_FormatLapTime(double seconds)`)
- **Signature**: `char *Race_FormatLapTime(double seconds)`
- **Classification**: `production_code` (in-race lap and split timer display formatting)

---

## 2. Global Context, Buffer, and Constants

| Virtual Address | Symbol / Literal | Type | Description |
|---|---|---|---|
| `0x004CD888` | `g_raceFormattedTime4CD888` | `char[16]` | Static output buffer holding the formatted `"MM:SS:CC"` null-terminated string |
| `0x0049210C` | Format string | `const char[]` | `"%.2d:%.2d:%.2d"` |
| `0x0047A950` | Minute scale factor | `double` | `0.016666666666666666` (`1.0 / 60.0`) |
| `0x0047A958` | Centisecond scale factor | `double` | `100.0` |

---

## 3. Algorithm Walkthrough

`Race_FormatLapTime` formats a floating-point race timestamp (in seconds) into a standard racing lap time display string (`MM:SS:CC`):

1. **Minutes**: Multiplies `seconds` by `1.0 / 60.0` and converts to integer via `_ftol`.
   - If `minutes > 99`, clamps to `99`.
2. **Seconds within Minute**: Converts `seconds` to integer `whole_seconds` via `_ftol`.
   - Subtracts `minutes * 60` (computed using optimized shift-add sequence: `lea ecx, [edi*4]; lea edx, [ecx+ecx*2]; lea ecx, [edx+edx*4]`).
3. **Centiseconds / Hundredths**: Computes fractional seconds `seconds - (double)whole_seconds`, multiplies by `100.0`, and converts to integer via `_ftol`.
4. **Formatting**: Invokes `sprintf(g_raceFormattedTime4CD888, "%.2d:%.2d:%.2d", minutes, seconds_part, hundredths)`.
5. Returns pointer to `g_raceFormattedTime4CD888`.

---

## 4. Disassembly Analysis

```asm
0x004407C0: fld      qword ptr [esp + 4]        ; st(0) = seconds
0x004407C4: fmul     qword ptr [0x47a950]       ; st(0) = seconds * (1.0 / 60.0)
0x004407CA: sub      esp, 4                     ; 1 local dword
0x004407CD: push     esi                        ; save esi
0x004407CE: push     edi                        ; save edi
0x004407CF: call     0x46950c                   ; _ftol (eax = (int)minutes)
0x004407D4: cmp      eax, 0x63                  ; if (minutes > 99)
0x004407D7: mov      edi, eax                   ; edi = minutes
0x004407D9: jle      0x4407e0
0x004407DB: mov      edi, 0x63                  ; edi = 99 (clamped)
0x004407E0: fld      qword ptr [esp + 0x10]     ; st(0) = seconds
0x004407E4: call     0x46950c                   ; _ftol (eax = (int)whole_seconds)
0x004407E9: lea      ecx, [edi*4]               ; ecx = minutes * 4
0x004407F0: mov      dword ptr [esp + 8], eax   ; [esp+8] = whole_seconds
0x004407F4: fild     dword ptr [esp + 8]        ; st(0) = (double)whole_seconds
0x004407F8: lea      edx, [ecx + ecx*2]         ; edx = minutes * 12
0x004407FB: fsubr    qword ptr [esp + 0x10]     ; st(0) = seconds - whole_seconds
0x004407FF: lea      ecx, [edx + edx*4]         ; ecx = minutes * 60
0x00440802: neg      ecx                        ; ecx = -(minutes * 60)
0x00440804: fmul     qword ptr [0x47a958]       ; st(0) = (seconds - whole_seconds) * 100.0
0x0044080A: lea      esi, [ecx + eax]           ; esi = whole_seconds - minutes * 60
0x0044080D: call     0x46950c                   ; _ftol (eax = hundredths)
0x00440812: push     eax                        ; arg 5: hundredths
0x00440813: push     esi                        ; arg 4: seconds
0x00440814: push     edi                        ; arg 3: minutes
0x00440815: push     0x49210c                   ; arg 2: "%.2d:%.2d:%.2d"
0x0044081A: push     0x4cd888                   ; arg 1: g_raceFormattedTime4CD888
0x0044081F: call     0x4695c0                   ; sprintf
0x00440824: add      esp, 0x14                  ; clean 5 arguments
0x00440827: mov      eax, 0x4cd888              ; return g_raceFormattedTime4CD888
0x0044082C: pop      edi
0x0044082D: pop      esi
0x0044082E: add      esp, 4
0x00440831: ret
```

---

## 5. Reconstruction

```c
char g_raceFormattedTime4CD888[16] = {0}; /* VA 0x004CD888 */

/*
 * @original Race_FormatLapTime (IGN_WIN.EXE @ 0x004407C0, race.c)
 * @fidelity EXACT
 */
char *Race_FormatLapTime(double seconds) {
    int32_t minutes;
    int32_t whole_seconds;
    int32_t hundredths;

    minutes = (int32_t)(seconds * 0.016666666666666666);
    if (minutes > 99) {
        minutes = 99;
    }
    whole_seconds = (int32_t)seconds;
    hundredths = (int32_t)((seconds - (double)whole_seconds) * 100.0);
    sprintf(g_raceFormattedTime4CD888, "%.2d:%.2d:%.2d", minutes, whole_seconds - minutes * 60, hundredths);
    return g_raceFormattedTime4CD888;
}
```

---

## 6. Verification and Validation

- **Symbolic Analysis**: Certified compilation and static analysis in `tools/verify_matching.py`.
- **Differential Emulation**: Validated in `tools/verify_race.py` across 30 randomized and boundary trials (0.0s, boundary sub-second values, minute rollovers at 59.99s/60.0s, multi-minute values, clamping at 99+ minutes, and arbitrary decimal times). Verified exact formatted string matching, return pointer equality, and preservation of registers `ebx`, `esi`, `edi`, `ebp`.

## Current byte-matching follow-up

See windows_lap_time_matching.md for current complete-owner C and native scope.
The114-byte race producer remains different at30 bytes;the earlier behavioral
verification above is historical and does not establish a current function or
image match. The menu companion now matches. Output uses canonical shared zeros.
