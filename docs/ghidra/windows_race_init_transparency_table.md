# Windows Authentic Race: Race_InitTransparencyTable (Lisa3D Rasterizer Transparency & Shade Setup)

Target: `Ignition/Ignition/IGN_WIN.EXE`
Preferred base VA: `0x00400000`

## 1. Binary Provenance & Extents

The authentic standard Windows release PE executable contains the transparency table allocation and initialization routine in `.text`:

| Function | RVA / VA | Size | FPO Record | SHA-256 Digest |
|---|---|---:|---|---|
| `Race_InitTransparencyTable` | `0x1B400` / `0x0041B400` | 102 bytes | `(102, 0, 0, 0)` | `7f87649dac7f01cff687c6e097aa407a63e05eeaebed14d85850814e2457a762` |

The routine allocates no stack frame (`locals = 0`), preserves no non-volatile registers (`regs = 0`), takes no parameters (`params = 0`), and returns via a simple `ret`.

## 2. Disassembly & Algorithmic Breakdown

```assembly
0041B400:  push    20000h             ; size = 128 KB (0x20000)
0041B405:  mov     eax, [0055307Ch]   ; g_raceMemoryPool (allocation pool ID)
0041B40A:  push    eax
0041B40B:  call    0045AFB0h          ; Mem_Calloc(g_raceMemoryPool, 0x20000)
0041B410:  add     esp, 8
0041B413:  mov     [00563CF8h], eax   ; g_pRaceTextureRawBuffer = raw allocated pointer
0041B418:  add     dword ptr [00494980h], 20000h ; g_raceMemoryBytesAllocated += 0x20000
0041B422:  test    eax, eax
0041B424:  jnz     short 0041B430h
0041B426:  call    00446560h          ; Mem_FatalOutOfMemory()
0041B42B:  mov     eax, [00563CF8h]
0041B430:  mov     [00563CF8h], eax
0041B435:  add     eax, 0FFFFh        ; eax += 65535
0041B43A:  and     eax, 0FFFF0000h    ; align up to 64KB boundary
0041B43F:  push    eax                ; pass 64KB-aligned buffer to table generator
0041B440:  mov     [00563CF8h], eax   ; store aligned table pointer in g_pRaceTextureRawBuffer
0041B445:  call    00402940h          ; Color_GenerateTransparencyTable(eax)
0041B44A:  add     esp, 4
0041B44D:  mov     ecx, [00563CF8h]   ; ecx = aligned transparency table pointer
0041B453:  mov     edx, [005DFE64h]   ; edx = g_pShadeTable
0041B459:  mov     [0063C5B4h], ecx   ; g_pLisaTransparencyLUT = ecx
0041B45F:  mov     [0063C5F4h], edx   ; g_pLisaShadeTable = edx
0041B465:  ret
```

## 3. Publication order in the C port

[Race_InitTransparencyTable](../../decomp/src/race.c) adds 131,072 bytes to
the allocation counter even for a null result. If the fatal handler returns,
it reads the raw pointer again. The function stores the raw pointer twice on
success, rounds up to the next 64 KiB boundary (keeping an aligned pointer)
and calls [the table generator](../../decomp/src/color.c). It then reads both
the current table and shade pointers before writing either renderer pointer.

The [comparison](../../tests/race_loading/loading.py) checks the repeated
writes, changed pointers at the generator boundary, wrapping addresses and
counter overflow. The [native driver](../../tests/race_loading/caller.c)
checks alignment, the pool entry and all 65,536 cells. The controlled
generator accepts synthetic addresses that would be unsafe to dereference.
There is no claim that a failed allocation can be used in a live race.
