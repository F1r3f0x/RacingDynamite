# Windows Menu Track Spline Management

## Overview

This document records the authentic binary analysis and C89 reconstruction of three track spline and AI navigation routines located in `menu.c` of `IGN_WIN.EXE`:
1. `Menu_FreeTrackSplineData` (`0x00415E90`, RVA `0x15E90`)
2. `Menu_FindTrackSplineNode` (`0x004160B0`, RVA `0x160B0`)
3. `Menu_DumpAISplineLists` (`0x004161C0`, RVA `0x161C0`)

---

## 1. Menu_FreeTrackSplineData (`0x00415E90`, RVA `0x15E90`)

### Binary Provenance
- **Virtual Address**: `0x00415E90` (RVA `0x15E90`)
- **Code Size**: 76 bytes
- **FPO Data**: `(76, 0, 0, 0)` - standard frame without FPO reservation
- **SHA-256**: `4b827dade46a54c70106d6f75272181ff9df3fed95ed422212d958d047620159`
- **Calling Convention**: `cdecl`
- **Signature**: `int32_t Menu_FreeTrackSplineData(void)`

### Disassembly
```assembly
00415e90  mov  eax, [0063a018] ; g_pRacerStats
00415e95  push eax
00415e96  call 004693b0        ; free
00415e9b  add  esp, 4
00415e9e  mov  eax, [0063a01c] ; g_pTrackSplineNodes
00415ea3  push eax
00415ea4  call 004693b0        ; free
00415ea9  add  esp, 4
00415eac  mov  eax, [0063a144] ; g_pTrackSplineBufferA
00415eb1  push eax
00415eb2  call 004693b0        ; free
00415eb7  add  esp, 4
00415eba  mov  eax, [0063a148] ; g_pTrackSplineBufferB
00415ebf  push eax
00415ec0  call 004693b0        ; free
00415ec5  add  esp, 4
00415ec8  mov  eax, [0063a024] ; g_pTrackSplinePointers
00415ecd  push eax
00415ece  call 004693b0        ; free
00415ed3  add  esp, 4
00415ed6  mov  eax, 1
00415edb  ret
```

### Purpose and Logic
Deallocates all dynamic buffers associated with track spline navigation, AI path node tables, and racer telemetry. Returns 1 on success.

---

## 2. Menu_FindTrackSplineNode (`0x004160B0`, RVA `0x160B0`)

### Binary Provenance
- **Virtual Address**: `0x004160B0` (RVA `0x160B0`)
- **Code Size**: 267 bytes
- **FPO Data**: `(267, 0, 3, 5140)`
- **SHA-256**: `cc23f4c1bd3bdb49fdb16f24eb23daf210e961558b62ffa352241d2108dd2437`
- **Calling Convention**: `cdecl`
- **Signature**: `void Menu_FindTrackSplineNode(int16_t section_idx, int16_t rail_idx, int16_t step_dir)`

### Purpose and Logic
Searches along the track spline network starting at `section_idx` and `rail_idx`, stepping forward or backward by `step_dir`:
1. Applies a single section correction using `g_TrackSplineCount` (`0x005287F8`): signed section versus full signed DWORD comparison, low-WORD subtraction or fresh low-WORD addition. This is not general modulo normalization.
2. Decrements the section with 16-bit wrapping, then clamps a signed-negative predecessor to zero.
3. Inspects primary spline pointer table `g_pTrackSplinePointers` (`0x0063A024`). If the specified rail entry is NULL, it flips the search rail (`rail = 1 - rail`).
4. Inspects secondary node pointer table `g_pTrackSplinePointersB` (`0x0063A158`).
5. Only if the node type flag `node_b[0] == 0`:
   - Checks if `node_list[1] != NULL`, or if `prev_list[1] == NULL`.
   - If either condition is met, checks whether `g_CurrentTrackIndex != 0` or the section index is outside the restricted range `[171, 173]`.
   - If valid, breaks out of search.
6. Advances section by `step_dir` and repeats.
7. Stores search outcome in globals:
   - `g_SplineResultSection` (`0x0063A150`): resulting section index (16-bit word).
   - `g_SplineResultRail` (`0x0063A152`): resulting rail index (16-bit word).
   - `g_SplineResultNodeId` (`0x0063A154`): low WORD of the node DWORD from `g_pTrackRoadSequence` (`0x00552F60`): stride 24 bytes per section, offset +0 for rail 0, offset +12 for any nonzero rail.

The current complete definition uses assembly-free C. See the
[behavioral contract, native AI span and limits](../ports/menu-spline-helpers.md).
There is no new bounds/null/zero-step guard or general termination guarantee.
Earlier differential and matching notes below remain historical evidence.

---

## 3. Menu_DumpAISplineLists (`0x004161C0`, RVA `0x161C0`)

### Binary Provenance
- **Virtual Address**: `0x004161C0` (RVA `0x161C0`)
- **Code Size**: 142 bytes
- **FPO Data**: `(142, 0, 1, 5124)`
- **SHA-256**: `27c867585a9e8424cc5acfd1e2c576b259f1f4d07d4433e2389e9165686d1ac5`
- **Calling Convention**: `cdecl`
- **Signature**: `void Menu_DumpAISplineLists(int32_t count)`

### String Literals and developer naming
The routine references the following strings in `.data`:
- `0x00493CD8`: `"w"`
- `0x00493CCC`: `"ailists.txt"`
- `0x00493CAC`: `"appsEnv[%d]:\t0x%.8x points to:"` (uncovered developer identifier `appsEnv` for track spline pointer array)
- `0x00493C98`: `"  0x%.8x(type%3d)"`
- `0x00493C90`: `"  NULL\n"`

### Purpose and Logic
Diagnostic logging helper:
1. Opens `"ailists.txt"` in write mode (`"w"`).
2. For each index `0 <= i < count`:
   - Prints `appsEnv[i]: 0x<ptr> points to:`.
   - Iterates through the NULL-terminated list of node pointers at `g_pTrackSplinePointers[i]`.
   - Prints each node's memory address and signed 8-bit node type (`*(const int8_t *)node`).
   - Terminates each list with `"  NULL\n"`.
3. Closes file with `fclose(fp)`.

---

## Differential Emulation and Matching Verification
- All three routines are verified with 25 differential trials each against authentic `IGN_WIN.EXE` in Unicorn 32-bit x86 emulation across diverse inputs, pointer topologies, boundary conditions, and file I/O states.
- Exact stack frame preservation, register preservation (`ebx`, `esi`, `edi`, `ebp`), and I/O call sequence parity verified.

### Pure C spline dump

The [review](../../tracking/behavior/0x161c0.json) compares the original with
the C routine at the CRT call boundary. A failed open ends the dump. Failed
prints do not stop traversal or prevent closing. Replacing the table or row
during the header changes the nodes printed, and shortening a list during a
node print changes the next iteration. A null row faults after its header.
The [native caller](../../tests/spline_dump/caller.c) checks signed types,
pointer text, CRLF and truncation on a negative count. No retail caller was
found. These tests establish neither gameplay use nor physical I/O failures.

### Historical complete-owner comparison of the spline dump

Ghidra identified the Windows image by SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
It reports no incoming reference to 0x4161C0 and one reference from the
dump to each of the five strings listed above. The source owns their 74
writable bytes as a single aggregate with fields at offsets 0, 8, 28,
60 and 72. Original absolute placement remains open.

The header prints the pointer loaded at 0x4161EB. After fprintf returns,
0x4161FE reads the global table again and 0x416204 loads the row again.
The comparison at 0x416207 dereferences that row unconditionally. A null
row faults, while a valid row whose first pointer is null prints the
terminator. The signed count test follows fopen, so zero and negative
counts still create and close the file when opening succeeds.

The previous C body retained the row across fprintf and explicitly
accepted a null row (138 bytes). Correcting both operations produced
142 bytes with pinned VC4.2. Register-qualified locals, reordered local
declarations, pre/post-increment traversal and while/do loop trials in
the complete menu unit still exchanged index ESI and count EBX or changed
other instructions. The closest C trial differed in eight bytes.
The assembly exception names the actual CRT callees, uses typed field
offsets and preserves the saved registers and both signed loop tests.
The whole 142-byte COFF extent agrees after verified relocation.

Adding this declaration also renumbers private numeric labels in the
complete menu object. Their existing bindings follow the same referencing
instructions, unchanged numeric storage and original addresses. The CDP
gate continues to verify its two private numeric cells and original operands.

## Test spline and settings filenames

The writable dump text begins at VA 493C90. Its short file mode starts at
493CD8. The next filename is CARS\TEST.AIS at 493CDC, 76 bytes from the
text base. A HIGHLOW relocation at RVA 94AD4 points to this string. The
following cell at RVA 94AD8 points to the writable ign_win.btz filename
at 47E940. The settings loader reads that cell at operand RVAs 19264,
19281, 1929E and 192B7. The track names begin at VA 494AE0. The test
spline pointer's presence establishes its initializer. Its runtime use
remains unknown.

The complete menu and race units renumber private VC4.2 binary64 constants.
The table gives the original operand RVAs and the current COFF symbols.
Each new reference has a zero addend and the eight initializer bytes match
the target cell.

| Original operand RVA | Target VA | COFF name |
|---|---|---|
| 3E00 | 479110 | $T28613 |
| 3E42 | 479128 | $T28615 |
| 43A7 | 479140 | $T28614 |
| C526 | 479278 | $T28836 |
| C566 | 479280 | $T28837 |
| 115C0 | 4793A8 | $T28786 |
| 11602 | 4793C0 | $T28787 |
| 407C6 | 47A950 | $T30100 |
| 40806 | 47A958 | $T30102 |
| ABC1, AD58 | 479200 | $T28661 |
