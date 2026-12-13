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
0041B405:  mov     eax, [0055307Ch]   ; g_variable55307C (allocation pool ID)
0041B40A:  push    eax
0041B40B:  call    0045AFB0h          ; Mem_Calloc(g_variable55307C, 0x20000)
0041B410:  add     esp, 8
0041B413:  mov     [00563CF8h], eax   ; g_variable563CF8 = raw allocated pointer
0041B418:  add     dword ptr [00494980h], 20000h ; g_variable494980 += 0x20000
0041B422:  test    eax, eax
0041B424:  jnz     short 0041B430h
0041B426:  call    00446560h          ; Mem_FatalOutOfMemory()
0041B42B:  mov     eax, [00563CF8h]
0041B430:  mov     [00563CF8h], eax
0041B435:  add     eax, 0FFFFh        ; eax += 65535
0041B43A:  and     eax, 0FFFF0000h    ; align up to 64KB boundary
0041B43F:  push    eax                ; pass 64KB-aligned buffer to table generator
0041B440:  mov     [00563CF8h], eax   ; store aligned table pointer in g_variable563CF8
0041B445:  call    00402940h          ; Color_GenerateTransparencyTable(eax)
0041B44A:  add     esp, 4
0041B44D:  mov     ecx, [00563CF8h]   ; ecx = aligned transparency table pointer
0041B453:  mov     edx, [005DFE64h]   ; edx = g_pShadeTable5DFE64
0041B459:  mov     [0063C5B4h], ecx   ; g_pLisaTransparencyLUT = ecx
0041B45F:  mov     [0063C5F4h], edx   ; g_pLisaShadeTable63C5F4 = edx
0041B465:  ret
```

## 3. C89 Representation

```c
void Race_InitTransparencyTable(void) {
    uint8_t *raw_buf;
    uint8_t *aligned_buf;

    raw_buf = (uint8_t *)Mem_Calloc(g_variable55307C, 0x20000);
    g_variable563CF8 = raw_buf;
    g_variable494980 += 0x20000;
    if (raw_buf == NULL) {
        Mem_FatalOutOfMemory();
        raw_buf = g_variable563CF8;
    }

    g_variable563CF8 = raw_buf;
    aligned_buf = (uint8_t *)(((uintptr_t)raw_buf + 0xFFFF) & ~(uintptr_t)0xFFFF);
    g_variable563CF8 = aligned_buf;

    Color_GenerateTransparencyTable(aligned_buf);

    g_pLisaTransparencyLUT = g_variable563CF8;
    g_pLisaShadeTable63C5F4 = g_pShadeTable5DFE64;
}
```
