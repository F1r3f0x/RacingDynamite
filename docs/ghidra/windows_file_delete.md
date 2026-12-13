# Windows File: File_Delete (0x00457660)

## Binary Provenance

- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Virtual Address**: `0x00457660`
- **Relative Virtual Address (RVA)**: `0x57660`
- **Byte Size**: `29` bytes
- **FPO Record**: `(29, 0, 1, 0)` -> 29 bytes, 0 locals, 1 parameter (4 bytes), standard frame (cdecl, caller pops 4 bytes)
- **SHA-256 Digest**: `7a324bda9cd9f86a686b08160312656cb19f298c4304a56dba1b0e6cdd5c8db5`
- **Relocations**: None (0 base relocations)
- **Fidelity**: `EXACT`

## Architecture & Subsystem Role

`File_Delete` (`0x00457660`) is the native file deletion wrapper in the file subsystem. It forwards the filename to CRT `remove` (`0x00469F90`) and maps the result to the engine's standard file status convention:
- Returns `1` if `remove` succeeds (returns `0`).
- Returns `2060` (`0x80C`) if `remove` fails (returns non-zero, e.g. `-1`).

This matches the 2000-series error code pattern used throughout `file.c` (`2000`, `2010`, `2030`, `2031`, `2040`, `2050`, `2060`, `2070`).

### Disassembly

```x86asm
00457660  mov  eax, dword ptr [esp+4] ; filename
00457664  push eax
00457665  call 0x00469F90             ; CRT remove(filename)
0045766A  add  esp, 4
0045766D  cmp  eax, 1
00457670  sbb  eax, eax
00457672  and  eax, 0xFFFFF7F5        ; -(2060 - 1)
00457677  add  eax, 0x0000080C        ; 2060
0045767C  ret
```

The MSVC compiler emits a branchless condition evaluation:
- If `remove` returns `0`: `0 - 1` borrows (`CF = 1`), `sbb eax, eax` yields `-1` (`0xFFFFFFFF`), `0xFFFFFFFF & 0xFFFFF7F5` yields `-2059`, and adding `2060` yields `1`.
- If `remove` returns non-zero (`>= 1` unsigned, including `-1` / `0xFFFFFFFF`): `CF = 0`, `sbb eax, eax` yields `0`, `and` yields `0`, and adding `2060` yields `2060`.

### Callers in IGN_WIN.EXE

All observed callers in `IGN_WIN.EXE` are inside `Menu_ResetGhostsCallback` (`0x00404790`), which deletes the 7 saved ghost replay files when triggered:
1. `0x0040479D`: `"GHOSTS\\CAPETHOR.GST"`
2. `0x004047AA`: `"GHOSTS\\MOOSEJAW.GST"`
3. `0x004047B7`: `"GHOSTS\\GOLDRUSH.GST"`
4. `0x004047C4`: `"GHOSTS\\SNAKEISL.GST"`
5. `0x004047D1`: `"GHOSTS\\YODELPEA.GST"`
6. `0x004047DE`: `"GHOSTS\\TOKYOBUL.GST"`
7. `0x004047EB`: `"GHOSTS\\LOSTRUIN.GST"`
