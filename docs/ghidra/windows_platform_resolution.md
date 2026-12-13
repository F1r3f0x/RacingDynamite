# Authentic Windows Display Resolution Configuration

Target Binary: `Ignition/Ignition/IGN_WIN.EXE`
Target SHA-256: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`

## Subsystem Overview

`Game_SetDisplayResolution` (VA `0x00418500`) configures the surface dimensions and bit depth according to the active resolution mode (`g_gameResolutionMode`), then triggers `Gfx_Rebuild()` to rebuild DirectDraw surfaces. If the mode switch fails, it formats an error message into `g_gameErrorMessage` and sets `g_gameGraphicsInitErrorFlag`.

### State and Global Variables

- `g_gameResolutionMode` (`0x00552FC0`): 32-bit integer selecting the resolution preset:
  - `0`: 320x200x8bpp (backbuffers = 1)
  - `1`: 640x480x8bpp (backbuffers = 1)
  - `2`: 800x600x8bpp (backbuffers = 1)
- `g_nativeSurfaceWidth` (`0x004BA6E0`): DirectDraw surface width in pixels.
- `g_nativeSurfaceHeight` (`0x004BA6E4`): DirectDraw surface height in pixels.
- `g_nativeSurfaceBitDepth` (`0x004BA6E8`): Surface color depth in bits per pixel (8).
- `g_nativeBackbufferCount` (`0x004BA6EC`): Count of DirectDraw backbuffers (1).
- `g_gameGraphicsInitErrorFlag` (`0x0054F970`): Error indicator flag set to 1 if `Gfx_Rebuild()` fails.
- `g_gameErrorMessage` (`0x006035F0`): 256-byte message buffer formatted with error details via `sprintf`.

---

## 1. Game_SetDisplayResolution

- **RVA**: `0x00018500` (VA: `0x00418500`)
- **Size**: 264 bytes
- **SHA-256**: `05ccdce1ab95ccd4e48f82057c42c55fae6f17d53a37048141670bea07e93187`
- **FPO Data**: `cbProcSize=264, cdwLocals=0, cdwParams=0, cbProlog=0, cbRegs=1, fHasSEH=0, fUseBP=0, cbFrame=0` `(264, 0, 0, 262)`
- **ABI**: `__cdecl`, `int32_t Game_SetDisplayResolution(void)`
- **Fidelity**: EXACT

### Authentic Disassembly

```asm
0x00418500: push esi
0x00418501: mov eax, dword ptr [0x00552FC0]   ; g_gameResolutionMode
0x00418506: test eax, eax
0x00418508: jne 0x0041855D
0x0041850a: mov dword ptr [0x004BA6E0], 0x140 ; 320
0x00418514: mov dword ptr [0x004BA6E4], 0xC8  ; 200
0x0041851e: mov dword ptr [0x004BA6E8], 8     ; 8 bpp
0x00418528: mov esi, 1
0x0041852d: mov dword ptr [0x004BA6EC], esi   ; 1 backbuffer
0x00418533: call 0x00456BE0                   ; Gfx_Rebuild()
0x00418538: test eax, eax
0x0041853a: jne 0x00418604                    ; success -> return 0
0x00418540: push 0x004989DC                   ; "Cannot use this graphics mode.\n"
0x00418545: push 0x006035F0                   ; g_gameErrorMessage
0x0041854a: call 0x004695C0                   ; sprintf
0x0041854f: add esp, 8
0x00418552: xor eax, eax
0x00418554: mov dword ptr [0x0054F970], esi   ; g_gameGraphicsInitErrorFlag = 1
0x0041855a: nop
0x0041855b: pop esi
0x0041855c: ret
0x0041855d: mov esi, 1
0x00418562: cmp eax, esi                      ; mode == 1
0x00418564: jne 0x004185B0
0x00418566: mov dword ptr [0x004BA6E0], 0x280 ; 640
0x00418570: mov dword ptr [0x004BA6E4], 0x1E0 ; 480
0x0041857a: mov dword ptr [0x004BA6E8], 8     ; 8 bpp
0x00418584: mov dword ptr [0x004BA6EC], esi   ; 1 backbuffer
0x0041858a: call 0x00456BE0                   ; Gfx_Rebuild()
0x0041858f: test eax, eax
0x00418591: jne 0x00418604
0x00418593: push 0x004989DC
0x00418598: push 0x006035F0
0x0041859d: call 0x004695C0
0x004185a2: add esp, 8
0x004185a5: xor eax, eax
0x004185a7: mov dword ptr [0x0054F970], esi
0x004185ad: nop
0x004185ae: pop esi
0x004185af: ret
0x004185b0: cmp eax, 2                        ; mode == 2
0x004185b3: jne 0x00418604
0x004185b5: mov dword ptr [0x004BA6E0], 0x320 ; 800
0x004185bf: mov dword ptr [0x004BA6E4], 0x258 ; 600
0x004185c9: mov dword ptr [0x004BA6E8], 8     ; 8 bpp
0x004185d3: mov esi, 1
0x004185d8: mov dword ptr [0x004BA6EC], esi   ; 1 backbuffer
0x004185de: call 0x00456BE0                   ; Gfx_Rebuild()
0x004185e3: test eax, eax
0x004185e5: jne 0x00418604
0x004185e7: push 0x004989DC
0x004185ec: push 0x006035F0
0x004185f1: call 0x004695C0
0x004185f6: add esp, 8
0x004185f9: xor eax, eax
0x004185fb: mov dword ptr [0x0054F970], esi
0x00418601: nop
0x00418602: pop esi
0x00418603: ret
0x00418604: xor eax, eax
0x00418606: pop esi
0x00418607: ret
```

## Complete translation unit and diagnostic operands

The failures for modes 0, 1 and 2 each clear EAX before storing the error
flag and returning. Successful rebuilds and unsupported modes reach the
common zero return at VA 0x00418604. The previous C implementation merged
the last failure with that return. With the explicit failure returns, the
pinned compiler reproduces the entire 264-byte procedure. When the flag
store faults in mode 2, EAX is already zero. The previous translation
still held the 31-character sprintf return value at that store.

All seven original HIGHLOW operands to the 32-byte diagnostic at
0x004989DC occur in Game_SetDisplayResolution (three), the track asset
loader at RVA 0x18DD0 (one) and Race_ConfigureScreenResolution (three).
Both complete source owners emit the same COFF literal and identical
string contents including the NUL. This establishes its original target
for relocation comparison. The linked pooled string is writable and all seven references share it.
Its absolute location and its position relative to the preceding font text
still differ from the original.
