# Menu_ParseModelChunks

## Binary Provenance
- Target: `Ignition/Ignition/IGN_WIN.EXE`
- VA: `0x00410170`
- RVA: `0x00010170`
- Size: 123 bytes (`0x7B`)
- SHA-256: `91c97ad1e50d89a5f7a325ebb9fe28f6c94ce644b4a0d0e3c48affe24c9acd81`
- Calling Convention: `__cdecl`
- Parameters: `const void *chunk`
- Return Value: `void`
- FPO: `(123, 1, 1, 774)` (123 bytes, 1 local dword, 1 parameter, prolog 7, uses FPO frame)
- Module: `menu` (`decomp/src/menu.c`, `decomp/include/menu.h`)

## Relocations
- `0x004101A5`: `0x004C4C50` (`g_menuModelChunkTable`)
- `0x004101B1`: `0x004C4C50` (`g_menuModelChunkTable`)
- `0x004101BB`: `0x004C4C50` (`g_menuModelChunkTable`)

## Assembly Implementation
```x86asm
0x00410170: 83ec04           sub       esp, 4
0x00410173: 53               push      ebx
0x00410174: 56               push      esi
0x00410175: 57               push      edi
0x00410176: 8b7c2414         mov       edi, dword ptr [esp + 0x14]
0x0041017A: 813f6c697878     cmp       dword ptr [edi], 0x7878696c
0x00410180: 7462             je        0x4101e4
0x00410182: 33f6             xor       esi, esi
0x00410184: 8b44240c         mov       eax, dword ptr [esp + 0xc]
0x00410188: 8b54240c         mov       edx, dword ptr [esp + 0xc]
0x0041018C: 8b0f             mov       ecx, dword ptr [edi]
0x0041018E: 81f96c693030     cmp       ecx, 0x3030696c
0x00410194: 740a             je        0x4101a0
0x00410196: 81f96c693031     cmp       ecx, 0x3130696c
0x0041019C: 7427             je        0x4101c5
0x0041019E: eb34             jmp       0x4101d4
0x004101A0: 8d4f08           lea       ecx, [edi + 8]
0x004101A3: 8b1d504c4c00     mov       ebx, dword ptr [0x4c4c50]
0x004101A9: 890c33           mov       dword ptr [ebx + esi], ecx
0x004101AC: 83c60c           add       esi, 0xc
0x004101AF: 8b1d504c4c00     mov       ebx, dword ptr [0x4c4c50]
0x004101B5: 895433f8         mov       dword ptr [ebx + esi - 8], edx
0x004101B9: 8b1d504c4c00     mov       ebx, dword ptr [0x4c4c50]
0x004101BF: 894433fc         mov       dword ptr [ebx + esi - 4], eax
0x004101C3: eb0f             jmp       0x4101d4
0x004101C5: 8b4704           mov       eax, dword ptr [edi + 4]
0x004101C8: 99               cdq
0x004101C9: 83e203           and       edx, 3
0x004101CC: 03c2             add       eax, edx
0x004101CE: 8d5708           lea       edx, [edi + 8]
0x004101D1: c1f802           sar       eax, 2
0x004101D4: 8b4f04           mov       ecx, dword ptr [edi + 4]
0x004101D7: 83c108           add       ecx, 8
0x004101DA: 03f9             add       edi, ecx
0x004101DC: 813f6c697878     cmp       dword ptr [edi], 0x7878696c
0x004101E2: 75a8             jne       0x41018c
0x004101E4: 5f               pop       edi
0x004101E5: 5e               pop       esi
0x004101E6: 5b               pop       ebx
0x004101E7: 83c404           add       esp, 4
0x004101EA: c3               ret
```

## Behavior and Semantics
1. Allocates 4 bytes of local stack space (`sub esp, 4`) and preserves callee-saved registers `ebx`, `esi`, and `edi`.
2. Reads the `chunk` parameter into `edi`.
3. Checks if the first tag is `0x7878696c` ("lixx" sentinel). If so, returns immediately.
4. Initializes chunk table byte offset `esi = 0`.
5. Iterates through consecutive model chunks:
   - Inspects chunk fourcc tag at `[edi]`:
     - If tag is `0x3130696c` ("li01"):
       - Extracts payload size `[edi + 4]`.
       - Computes dword count via arithmetic division by 4: `li01_dwords = size / 4`.
       - Records payload pointer: `li01_data = edi + 8`.
     - If tag is `0x3030696c` ("li00"):
       - Emits a 12-byte entry into `g_menuModelChunkTable` (`0x004C4C50`):
         - `table[offset + 0] = edi + 8` (li00 data pointer)
         - `table[offset + 4] = li01_data` (associated li01 data pointer)
         - `table[offset + 8] = li01_dwords` (associated li01 dword count)
       - Advances `offset += 12`.
   - Advances stream pointer: `edi += *(int32_t*)(edi + 4) + 8`.
   - Continues until the "lixx" sentinel is encountered.
6. Restores preserved registers and returns.

## Callers and Integration
- Called at `0x0041015E` in `Menu_LoadModelChunks` (menu vehicle model loading pipeline)

## Validation
- Reconstructed in readable C89 in `decomp/src/menu.c` and declared in `decomp/include/menu.h`.
- Differential Unicorn emulation in `tools/verify_menu.py` (Test 56):
  - 27 differential trials testing empty streams, single li01/li00 pairs, multiple li00 chunks bound to one li01, multi-pair sequences, skipped interleaved chunks, and varied alignments.
  - Verifies exact register preservation (`ebx`, `esi`, `edi`, `ebp`) and bit-exact memory state of the populated chunk table.
- Validated via `tools/verify_matching.py` and `tools/verify_fidelity.py`.
