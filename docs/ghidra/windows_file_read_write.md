# File_ReadAt and File_Write: Windows binary I/O wrapper provenance

`File_ReadAt` (`0x00457420`, RVA `0x57420`) and `File_Write` (`0x00457590`, RVA
`0x57590`) are reconstructed in production C89 in `decomp/src/file.c` alongside
the existing `file.c` wrapper cluster (`File_LoadToMemory`, `File_GetStreamSize`,
`File_GetSize`, `File_Delete`, `File_Rename`, and `File_CheckReadable`). Both
routines are validated by `tools/verify_file_helpers.py` against the authentic
`IGN_WIN.EXE` target (`Ignition/Ignition/IGN_WIN.EXE`, SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`, image base
`0x00400000`).

| Semantic name | VA / RVA | Bytes / FPO | Routine SHA-256 |
| --- | --- | --- | --- |
| `File_ReadAt` | `0x00457420` / `0x57420` | 123 / `(123, 2, 4, 0x209)` | `36a70e26ad888272691cc85c8761d1b0c72388e5cd760f047b6963b57a868025` |
| `File_Write` | `0x00457590` / `0x57590` | 84 / `(84, 0, 3, 0x206)` | `371702031d00af94efed9551aa048dd3b445714854b814e15d8e4112fa1de50a` |

## `File_ReadAt` (`0x00457420` / RVA `0x57420`)

### ABI and Stack Frame
- Calling convention: `__cdecl`, 4 stack parameters (`const char *filename`,
  `void *buffer`, `unsigned int size`, `long offset`), 2 local dwords (`sub esp, 8`
  for the 64-bit `fpos_t` position structure), saves `ESI` and `EDI`.
- HIGHLOW relocation: RVA `0x5742A` -> VA `0x0047C040` (`"rb\0"`, bytes `72 62 00`).
- Direct calls:
  - `0x0045742F` -> `0x00469390` (`fopen`)
  - `0x0045745B` -> `0x00469D20` (`fsetpos`)
  - `0x00457470` -> `0x00469170` (`fread`)
  - `0x00457488` -> `0x00469100` (`fclose`)

### Behavioral Contract
1. Calls `fopen(filename, "rb")`. If the returned stream pointer is `NULL`,
   returns error code `2000` (`0x7D0`) without writing `g_fileErrorLine`.
2. Sign-extends the signed 32-bit `offset` parameter (`cdq` into `EAX:EDX`) into
   the 64-bit stack local `fpos_t` (`[esp+8] = offset`, `[esp+12] = (offset < 0) ? -1 : 0`),
   and calls `fsetpos(stream, position)`. Its return value is ignored.
3. Calls `fread(buffer, 1, size, stream)`. If the returned element count does not
   equal `size`, returns error code `2010` (`0x7DA`) immediately without calling
   `fclose(stream)`.
4. Calls `fclose(stream)`, ignores its return value, and returns `1`.

### Verified Callers in `IGN_WIN.EXE`
- `0x00405A66` and `0x00405B79` (menu configuration/save data readers).
- `0x0043BDDA` (mesh/track chunk reader).

## `File_Write` (`0x00457590` / RVA `0x57590`)

### ABI and Stack Frame
- Calling convention: `__cdecl`, 3 stack parameters (`const char *filename`,
  `const void *buffer`, `unsigned int size`), 0 local dwords, saves `ESI` and `EDI`.
- HIGHLOW relocation: RVA `0x57597` -> VA `0x0049C9C4` (`"wb\0"`, bytes `77 62 00`).
- Direct calls:
  - `0x0045759C` -> `0x00469390` (`fopen`)
  - `0x004575BF` -> `0x00469B20` (`fwrite`)
  - `0x004575D4` -> `0x00469100` (`fclose`)

### Behavioral Contract
1. Calls `fopen(filename, "wb")`. If the returned stream pointer is `NULL`,
   returns error code `2000` (`0x7D0`) without writing `g_fileErrorLine`.
2. Calls `fwrite(buffer, 1, size, stream)`. If the returned element count does not
   equal `size`, returns error code `2020` (`0x7E4`) immediately without calling
   `fclose(stream)`.
3. Calls `fclose(stream)`, ignores its return value, and returns `1`.

### Verified Callers in `IGN_WIN.EXE`
- `0x00405B0C` and `0x00405CC2` (menu configuration/save data writers).
- `0x0041E6DC`, `0x0042CC30`, `0x004416FE`, `0x00441E51`, `0x00441E83`, and
  `0x004463C0` (replay, ghost, and capture writers).
