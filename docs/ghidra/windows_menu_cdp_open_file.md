# Menu_CdpOpenFile

## Binary Provenance
- Target: `Ignition/Ignition/IGN_WIN.EXE`
- VA: `0x00412580`
- RVA: `0x00012580`
- Size: 131 bytes (`0x83`)
- SHA-256: `30dd2a5b838aa41cbe5ebf09a7c9c9c8a1e8449de6d9fede5152b4b0fc911da7`
- Calling Convention: `__cdecl`
- Parameters: `MenuCdpStream *cdp`
- Return Value: `int32_t` (1 on success, 0 on failure / invalid header)
- FPO: `(131, 0, 1, 518)` (131 bytes, 0 locals, 1 parameter, prolog 6, uses FPO frame)
- Module: `menu` (`decomp/src/menu.c`, `decomp/include/menu.h`)

## Relocations
- None (pure relative offset indexing within loaded buffer)

## Assembly Implementation
```x86asm
0x00412580: 8b542404         mov       edx, dword ptr [esp + 4]
0x00412584: 53               push      ebx
0x00412585: 56               push      esi
0x00412586: 8b32             mov       esi, dword ptr [edx]
0x00412588: c7421600000000   mov       dword ptr [edx + 0x16], 0
0x0041258F: 8a4e01           mov       cl, byte ptr [esi + 1]
0x00412592: 8a5e02           mov       bl, byte ptr [esi + 2]
0x00412595: 8a4603           mov       al, byte ptr [esi + 3]
0x00412598: 803e43           cmp       byte ptr [esi], 0x43
0x0041259B: 7561             jne       0x4125fe
0x0041259D: 80f944           cmp       cl, 0x44
0x004125A0: 755c             jne       0x4125fe
0x004125A2: 80fb50           cmp       bl, 0x50
0x004125A5: 7557             jne       0x4125fe
0x004125A7: 84c0             test      al, al
0x004125A9: 7553             jne       0x4125fe
0x004125AB: 66837e0464       cmp       word ptr [esi + 4], 0x64
0x004125B0: 7405             je        0x4125b7
0x004125B2: 33c0             xor       eax, eax
0x004125B4: 5e               pop       esi
0x004125B5: 5b               pop       ebx
0x004125B6: c3               ret
0x004125B7: 8d4610           lea       eax, [esi + 0x10]
0x004125BA: 894210           mov       dword ptr [edx + 0x10], eax
0x004125BD: 8d8610030000     lea       eax, [esi + 0x310]
0x004125C3: 89421a           mov       dword ptr [edx + 0x1a], eax
0x004125C6: 89421e           mov       dword ptr [edx + 0x1e], eax
0x004125C9: 668b4e06         mov       cx, word ptr [esi + 6]
0x004125CD: 66894a08         mov       word ptr [edx + 8], cx
0x004125D1: 668b5e08         mov       bx, word ptr [esi + 8]
0x004125D5: 66895a0a         mov       word ptr [edx + 0xa], bx
0x004125D9: 668b460a         mov       ax, word ptr [esi + 0xa]
0x004125DD: 6689420c         mov       word ptr [edx + 0xc], ax
0x004125E1: b801000000       mov       eax, 1
0x004125E6: 668b4e0c         mov       cx, word ptr [esi + 0xc]
0x004125EA: 5e               pop       esi
0x004125EB: 66894a0e         mov       word ptr [edx + 0xe], cx
0x004125EF: 5b               pop       ebx
0x004125F0: c7421601000000   mov       dword ptr [edx + 0x16], 1
0x004125F7: 66c742140000     mov       word ptr [edx + 0x14], 0
0x004125FD: c3               ret
0x004125FE: 33c0             xor       eax, eax
0x00412600: 5e               pop       esi
0x00412601: 5b               pop       ebx
0x00412602: c3               ret
```

## Behavior and Semantics
1. Loads the stream pointer `cdp` from `[esp + 4]` and preserves callee-saved registers `ebx` and `esi`.
2. Obtains raw file buffer pointer `file_data` from `cdp->file_data` (`[edx]`).
3. Resets `cdp->is_open = 0` (`[edx + 0x16] = 0`).
4. Verifies 4-byte header signature:
   - `file_data[0] == 'C'` (`0x43`)
   - `file_data[1] == 'D'` (`0x44`)
   - `file_data[2] == 'P'` (`0x50`)
   - `file_data[3] == '\0'` (`0x00`)
   If any character differs, restores registers and returns 0.
5. Verifies 16-bit format version:
   - `*(int16_t*)(file_data + 4) == 100` (`0x0064`).
   If the version is not 100, restores registers and returns 0.
6. Populates stream metadata and buffer pointers:
   - `cdp->palette = file_data + 0x10` (768-byte palette at `[edx + 0x10]`)
   - `cdp->frame_data_start = file_data + 0x310` (`[edx + 0x1A]`)
   - `cdp->cur_frame_ptr = file_data + 0x310` (`[edx + 0x1E]`)
   - `cdp->frame_count = *(int16_t*)(file_data + 6)` (`[edx + 0x08]`)
   - `cdp->loop_flag = *(int16_t*)(file_data + 8)` (`[edx + 0x0A]`)
   - `cdp->width = *(int16_t*)(file_data + 10)` (`[edx + 0x0C]`)
   - `cdp->height = *(int16_t*)(file_data + 12)` (`[edx + 0x0E]`)
   - `cdp->is_open = 1` (`[edx + 0x16]`)
   - `cdp->current_frame = 0` (`[edx + 0x14]`)
7. Restores registers and returns 1.

## Callers and Integration
- Called at `0x00402EC8` in `Menu_Tick`
- Called at `0x00409B6A` in `Menu_ProcessPageKey`
(during menu animation loading and playback initialization)

## Validation
- Reconstructed in readable C89 in `decomp/src/menu.c` and declared in `decomp/include/menu.h`.
- Differential Unicorn emulation in `tools/verify_menu.py` (Test 55):
  - 25 differential trials testing valid headers across varying dimensions, frame counts, loop modes, invalid magic signatures, and unsupported versions.
  - Verifies exact register preservation (`ebx`, `esi`, `edi`, `ebp`), return code (`eax == 1` or `0`), and all 34 bytes of the `MenuCdpStream` structure.
- Validated via `tools/verify_matching.py` and `tools/verify_fidelity.py`.
