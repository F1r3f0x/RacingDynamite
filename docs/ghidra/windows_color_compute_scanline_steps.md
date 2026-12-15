# Windows Color: Color_ComputeScanlineSteps (0x004022B0)

## Binary Provenance

- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Virtual Address**: `0x004022B0`
- **Relative Virtual Address (RVA)**: `0x22B0`
- **Byte Size**: `112` bytes
- **FPO Record**: `(112, 0, 3, 5137)` -> 112 bytes, 0 locals, 3 parameters (12 bytes), flags 0x1411 (preserves EBX, ESI, EDI, EBP)
- **SHA-256 Digest**: `4ad5b394bacd6a57d883cf1e6323e870163d8929b641141fbde66a1fb2e004f2`
- **Fidelity**: `EXACT`

## Architecture & Subsystem Role

`Color_ComputeScanlineSteps` (`0x004022B0`) is an integer scanline bank step calculator retained in the color / rasterizer translation unit from the original 320x240 DOS VGA/ModeX bank-switching pipeline:
- It tracks scanlines up to `height = 240` (`0xF0`).
- It models memory offsets within a 64KB bank window between `0xA0000` and `0xB0000` with scanline stride `0x140` (320 bytes) and sub-step stride `0x500` (1280 bytes).
- It calculates the number of remaining vertical steps before bank boundaries are encountered.

### Disassembly Analysis

```x86
0x004022b0: push ebx                       ; preserve EBX, ESI, EDI, EBP
0x004022b1: xor ecx, ecx                   ; ecx = 0 (running offset accumulator)
0x004022b3: push esi
0x004022b4: xor eax, eax
0x004022b6: push edi
0x004022b7: mov esi, 0xf0                  ; esi = 240 (scanlines)
0x004022bc: mov ebx, dword ptr [esp+0x14]  ; ebx = start_stride (second caller slot)
0x004022c0: push ebp
0x004022c1: cdq
0x004022c2: idiv dword ptr [esp+0x1c]      ; eax = 0 / divisor
; Loop target:
0x004022c6: mov edi, ecx
0x004022c8: mov ebp, 0x500                 ; ebp = 1280 (0x500)
0x004022cd: imul eax, dword ptr [esp+0x1c]
0x004022d2: sub edi, eax                   ; edi = offset - bank * divisor
0x004022d4: mov eax, 0xb0000
0x004022d9: add edi, 0xa0000               ; edi = 0xA0000 + rem
0x004022df: sub eax, edi                   ; eax = 0x10000 - rem
0x004022e1: cdq
0x004022e2: idiv ebp                       ; eax = (0x10000 - rem) / 1280
0x004022e4: cmp esi, eax
0x004022e6: jge 0x4022ea
0x004022e8: mov eax, esi                   ; eax = min(esi, step_count)
0x004022ea: sub esi, eax
0x004022ec: test esi, esi
0x004022ee: jle 0x40231b                   ; if (esi <= 0) return eax
0x004022f0: lea edx, [eax+eax*4]
0x004022f3: dec esi
0x004022f4: shl edx, 8                     ; edx = eax * 1280
0x004022f7: lea eax, [eax+eax*4]
0x004022fa: shl eax, 6                     ; eax = eax * 320
0x004022fd: add ecx, edx                   ; ecx += eax * 1280
0x004022ff: add ebx, eax                   ; ebx += eax * 320
0x00402301: mov eax, ecx
0x00402303: cdq
0x00402304: idiv dword ptr [esp+0x1c]      ; eax = ecx / divisor
0x00402308: inc eax
0x00402309: test esi, esi
0x0040230b: jle 0x40231b                   ; if (esi <= 0) return eax
0x0040230d: add ecx, 0x500                 ; ecx += 1280
0x00402313: add ebx, 0x140                 ; ebx += 320
0x00402319: jmp 0x4022c6                   ; loop back
; Epilogue:
0x0040231b: pop ebp
0x0040231c: pop edi
0x0040231d: pop esi
0x0040231e: pop ebx
0x0040231f: ret
```

## Validation Strategy

1. **Compiler & ABI**:
   - C89, `__cdecl`, i686.
   - Preserves EBX, ESI, EDI, EBP.
   - No external calls, pure integer math.

2. **Differential Emulation**:
   - Compare return values in Unicorn between authentic `IGN_WIN.EXE` and `color_validation.dll`.
   - Historical tests varied the start stride, the unused first slot and the divisor.

Historical reconstruction: [small-leaf matching](windows_color_small_leaves_matching.md) documents the complete-region register/caller-slot/evaluation and partial-fault exceptions, frame assertions, original cycles and fresh paired/native source-unit evidence. Ordinary output agreement is separate from a full instruction or executable match.

The [reviewed C port](../ports/color-builders.md) checks the returned values, the zero-divisor exception and repeating states. The running byte-stride accumulator never contributes to the return.
