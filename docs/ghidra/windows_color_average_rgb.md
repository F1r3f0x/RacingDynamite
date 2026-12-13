# Windows Color: Color_AverageRGB (0x00402690)

## Binary Provenance

- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Virtual Address**: `0x00402690`
- **Relative Virtual Address (RVA)**: `0x2690`
- **Byte Size**: `36` bytes
- **FPO Record**: `(36, 0, 1, 259)` -> 36 bytes, 0 locals, 1 parameter (4 bytes), flags 0x0103 (preserves EBX)
- **SHA-256 Digest**: `75564deff8a9ff4e84d0b67d8ef90c3c8e76a6efbd637e3deabc8421e3ec3a16`
- **Fidelity**: `EXACT`

## Architecture & Subsystem Role

`Color_AverageRGB` (`0x00402690`) calculates the average intensity of a 24-bit RGB triplet `(r + g + b) / 3`.
It is called by `0x004024E0` across four loops to classify 256-color palette entries into brightness bands (`< 0x60`, `0x20..0xA0`, `0x60..0xE0`, `> 0xA0`) for chromaticity mapping and shading calculations.

### Disassembly Analysis

```x86
0x00402690: push ebx                    ; save callee-saved register EBX
0x00402691: xor edx, edx                ; edx = 0
0x00402693: mov eax, dword ptr [esp+8]  ; eax = rgb pointer
0x00402697: xor ecx, ecx                ; ecx = 0
0x00402699: xor ebx, ebx                ; ebx = 0
0x0040269b: nop
0x0040269c: mov cl, byte ptr [eax+1]    ; cl = rgb[1] (green)
0x0040269f: mov dl, byte ptr [eax+2]    ; dl = rgb[2] (blue)
0x004026a2: add edx, ecx                ; edx = green + blue
0x004026a4: mov bl, byte ptr [eax]      ; bl = rgb[0] (red)
0x004026a6: mov ecx, 3                  ; ecx = 3 (divisor)
0x004026ab: nop
0x004026ac: lea eax, [edx+ebx]          ; eax = red + green + blue
0x004026af: pop ebx                     ; restore EBX
0x004026b0: cdq                         ; sign-extend eax into edx:eax
0x004026b1: idiv ecx                    ; signed divide by 3 -> quotient in eax
0x004026b3: ret                         ; return quotient in EAX
```

### Signature & Calling Convention

```c
int32_t Color_AverageRGB(const uint8_t *rgb);
```

- **Calling Convention**: `__cdecl`
- **Parameter**: `rgb` pointer to 3 consecutive unsigned bytes `[R, G, B]`.
- **Return Value**: Integer average intensity in `EAX`.
