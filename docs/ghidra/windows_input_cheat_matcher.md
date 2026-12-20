# Windows Authentic Input: Circular Character Queue Cheat Code Matcher

Target: `Ignition/Ignition/IGN_WIN.EXE`
Preferred base VA: `0x00400000`

## 1. Binary Provenance & Extents

The authentic standard Windows release PE executable contains the cheat code matcher routine in `.text`:

| Function | RVA / VA | Size | FPO Record | SHA-256 Digest |
|---|---|---:|---|---|
| `Input_MatchCheatCode` | `0x56120` / `0x00456120` | 55 bytes | `(55, 0, 1, 261)` | `3d958c1a91026e3e6805688307484361ad1ed5163ebc811a4f6f6dee77db93e2` |

The routine allocates 0 local dwords on stack, takes 1 parameter dword on stack (`char *code`), preserves register `edi`, and returns `char *` (`eax`).

Ghidra MCP inspection corroborated the 55-byte extent, instructions, and caller at VA `0x00409EFA` in `Menu_UpdateCheatCodes`. The active target is the user-provided Ghidra selection; the local PE fingerprint was verified independently. The seven cheat strings are in writable `.data`, matching the in-place uppercase operation.

## 2. Disassembly & Algorithmic Breakdown

### 2.1 String Uppercasing

1. Passes input string `code` to `_strupr`:
   - `_strupr(code)` (VA `0x00478A40`)
   - Normalizes any lowercase characters to uppercase in place.

### 2.2 Substring Search

1. Passes haystack `g_nativeCharacterQueue.bytes` (`0x0050DE18`, 64 bytes) and needle `code` to `strstr`:
   - `match = strstr((const char *)g_nativeCharacterQueue.bytes, code)` (VA `0x00469CA0`)
2. Evaluates search result:
   - If `match == NULL`: jumps to return `NULL`.
   - If `match != NULL`:
     - Overwrites entire 64-byte character ring buffer with `0xFF` (`rep stosd` of `0xFFFFFFFF` across 16 dwords) so the cheat cannot be matched repeatedly on subsequent frames.
     - Returns pointer `match` (non-null, pointing to the match within the queue).

## 3. Verification Plan

1. Declare `Input_MatchCheatCode` in `decomp/include/input.h` with alias `Input_MatchCheatCode`.
2. Implement exact C89 logic in `decomp/src/input.c`.
3. Export `Input_MatchCheatCode` in the build and model its existing menu caller in the verifier.
4. Run 50 differential Unicorn emulation trials in `tools/verify_input_cheat.py`:
   - Trials with matching cheat sequences (including `SURMULE`, `SLASKTRATT`, `SKOJARE`, etc.) at various ring offsets.
   - Trials with lowercase cheat strings verifying uppercase conversion.
   - Trials with non-matching strings verifying `NULL` return and non-cleared queue.
   - Buffer clear verification (`0xFF` across all 64 bytes).
   - Preserved registers `ebx`, `esi`, `edi`, `ebp`.
5. Record metadata in `database/decomp.db` and synchronize outputs via `tools/workflow.py complete`.
