# File_OpenInSearchPaths: Windows search-path stream opener provenance

`File_OpenInSearchPaths` (`0x004576E0`, RVA `0x576E0`) is the final routine in the
contiguous `file.c` wrapper block (`0x00457420` - `0x00457792`, immediately
preceding `Lisa_PrintVersion` at `0x004577A0`). It is reconstructed in
production C89 in `decomp/src/file.c` and validated in `tools/verify_file_helpers.py`
against the authentic `IGN_WIN.EXE` target (`Ignition/Ignition/IGN_WIN.EXE`,
SHA-256 `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`,
image base `0x00400000`).

| Semantic name | VA / RVA | Bytes / FPO | Routine SHA-256 |
| --- | --- | --- | --- |
| `File_OpenInSearchPaths` | `0x004576E0` / `0x576E0` | 179 / `(179, 129, 2, 0x1411)` | `e024fba1df2e30f3e9b3d77a50cf7e837d60e83d7f3a0950687f7f260c759739` |

## ABI and Stack Frame

- Calling convention: `__cdecl`, 2 stack parameters (`const char *filename`,
  `const char * const *searchPaths`), 129 local dwords (`sub esp, 0x204`, 516
  bytes for `char fullPath[516]`), saves `EBX`, `ESI`, `EDI`, and `EBP`.
- HIGHLOW relocation: RVA `0x5777B` -> VA `0x004BA798` (`"rb+\0"`, bytes
  `72 62 2B 00`, located immediately between `"r\0"` at `0x004BA794` and
  `"1.00.1\0"` at `0x004BA79C`).
- Direct calls:
  - `0x00457752` -> `0x004576B0` (`File_CheckReadable`)
  - `0x00457780` -> `0x00469390` (`fopen`)
- Inline string operations: MSVC `/Oi` intrinsics (`repne scasb`, `rep movsd`,
  `rep movsb`) copy `*searchPaths` into `fullPath` and concatenate `filename`
  onto `fullPath` without external `strcpy`/`strcat` calls.

## Behavioral Contract and Original Quirks

1. Reads `*searchPaths` (`mov eax, [ebx]`) and checks the first byte (`cmp byte
   ptr [eax], 0`). If the first search path string is empty (`""`), returns
   `NULL` (`0`) immediately without dereferencing `filename` or calling any
   helper.
2. In a `do { ... } while ((*++searchPaths)[0] != '\0')` loop:
   - Copies the NUL-terminated prefix `*searchPaths` into `fullPath`.
   - Appends the NUL-terminated `filename` onto `fullPath`.
   - Calls `File_CheckReadable(filename)` (`push ebp; call 0x4576B0`), passing
     `filename` rather than `fullPath`, and tests `test eax, eax; jne 0x457776`
     (`File_CheckReadable(filename) != 0`). Because `File_CheckReadable` returns
     `1` on readable files and `2031` (`0x7EF`) on failure, both outcomes are
     non-zero in normal execution; both the argument choice (`filename`) and the
     non-zero test are preserved in `decomp/src/file.c` for authentic binary
     behavior.
   - When `File_CheckReadable(filename) != 0`, calls `fopen(fullPath, "rb+")`
     and returns the resulting `FileStream *` directly.
3. If all non-empty entries in `searchPaths` are exhausted (reachable if
   `File_CheckReadable` returns `0`), returns `NULL` (`0`).
