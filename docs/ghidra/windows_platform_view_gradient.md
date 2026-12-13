# Authentic Windows View Gradient Table Initialization

Target Binary: `Ignition/Ignition/IGN_WIN.EXE`
Target SHA-256: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`

## Subsystem Overview

`Game_InitViewGradientTable` (VA `0x004200E0`, RVA `0x000200E0`) allocates a 324,000-byte perspective gradient / depth mask table (`800 * 405` bytes) from the primary game memory pool `g_gameMainPoolId` via `Mem_Calloc(g_gameMainPoolId, 324000)`, stores the returned buffer in `g_gameViewGradientTable` (`0x00553080`), and populates it with nested V-shaped concentric value bands (values `20`, `5`, `4`, `3`, `2`, `1`, `0`) centered horizontally at pixel 400 across 405 scanlines.

### State and Global Variables

- `g_gameMainPoolId` (`0x005530E8`): 32-bit memory pool handle for general game allocations.
- `g_gameViewGradientTable` (`0x00553080`): 32-bit pointer to the 324,000-byte perspective table.

---

## 1. Game_InitViewGradientTable

- **RVA**: `0x000200E0` (VA: `0x004200E0`)
- **Size**: 349 bytes
- **SHA-256**: `3137eda4372fe493953f1ee5c328297ed0b470aafa687e1c839e04ff9c3aa2c3`
- **FPO Data**: `cbProcSize=349, cdwLocals=0, cdwParams=0, cbProlog=0, cbRegs=2, fHasSEH=0, fUseBP=0, cbFrame=0` `(349, 0, 0, 519)`
- **ABI**: `__cdecl`, `void Game_InitViewGradientTable(void)`
- **Fidelity**: EXACT

### Authentic Disassembly

```asm
0x004200E0: push esi
0x004200E1: mov eax, dword ptr [0x005530E8] ; g_gameMainPoolId
0x004200E6: push edi
0x004200E7: push 0x4f1a0                   ; 324000 bytes
0x004200EC: push eax
0x004200ED: call 0x0045AFB0                ; Mem_Calloc(pool, size)
0x004200F2: add esp, 8
0x004200F5: mov dword ptr [0x00553080], eax; g_gameViewGradientTable
0x004200FA: xor eax, eax
0x004200FC: mov ecx, dword ptr [0x00553080]
0x00420102: inc eax
0x00420103: cmp eax, 0x4f1a0
0x00420108: mov byte ptr [ecx + eax - 1], 0x14
0x0042010D: jl 0x004200FC
0x0042010F: xor edx, edx                   ; row = 0
0x00420111: xor ecx, ecx                   ; row_offset = 0
0x00420113: mov esi, 0x190                 ; 400
0x00420118: lea eax, [edx + 0x190]         ; 400 + row
0x0042011E: sub esi, edx                   ; 400 - row
0x00420120: cmp esi, eax
0x00420122: jge 0x00420141
0x00420124: test esi, esi
0x00420126: jl 0x0042013C
0x00420128: cmp esi, 0x320
0x0042012E: jge 0x0042013C
0x00420130: mov edi, dword ptr [0x00553080]
0x00420136: add edi, esi
0x00420138: mov byte ptr [edi + ecx], 5
0x0042013C: inc esi
0x0042013D: cmp esi, eax
0x0042013F: jl 0x00420124
0x00420141: mov esi, 0x191
0x00420146: lea eax, [edx + 0x18f]
0x0042014C: sub esi, edx
0x0042014E: cmp esi, eax
0x00420150: jge 0x0042016F
0x00420152: test esi, esi
0x00420154: jl 0x0042016A
0x00420156: cmp esi, 0x320
0x0042015C: jge 0x0042016A
0x0042015E: mov edi, dword ptr [0x00553080]
0x00420164: add edi, esi
0x00420166: mov byte ptr [edi + ecx], 4
0x0042016A: inc esi
0x0042016B: cmp esi, eax
0x0042016D: jl 0x00420152
0x0042016F: mov esi, 0x192
0x00420174: lea eax, [edx + 0x18e]
0x0042017A: sub esi, edx
0x0042017C: cmp esi, eax
0x0042017E: jge 0x0042019D
0x00420180: test esi, esi
0x00420182: jl 0x00420198
0x00420184: cmp esi, 0x320
0x0042018A: jge 0x00420198
0x0042018C: mov edi, dword ptr [0x00553080]
0x00420192: add edi, esi
0x00420194: mov byte ptr [edi + ecx], 3
0x00420198: inc esi
0x00420199: cmp esi, eax
0x0042019B: jl 0x00420180
0x0042019D: mov esi, 0x193
0x004201A2: lea eax, [edx + 0x18d]
0x004201A8: sub esi, edx
0x004201AA: cmp esi, eax
0x004201AC: jge 0x004201CB
0x004201AE: test esi, esi
0x004201B0: jl 0x004201C6
0x004201B2: cmp esi, 0x320
0x004201B8: jge 0x004201C6
0x004201BA: mov edi, dword ptr [0x00553080]
0x004201C0: add edi, esi
0x004201C2: mov byte ptr [edi + ecx], 2
0x004201C6: inc esi
0x004201C7: cmp esi, eax
0x004201C9: jl 0x004201AE
0x004201CB: mov esi, 0x194
0x004201D0: lea eax, [edx + 0x18c]
0x004201D6: sub esi, edx
0x004201D8: cmp esi, eax
0x004201DA: jge 0x004201F9
0x004201DC: test esi, esi
0x004201DE: jl 0x004201F4
0x004201E0: cmp esi, 0x320
0x004201E6: jge 0x004201F4
0x004201E8: mov edi, dword ptr [0x00553080]
0x004201EE: add edi, esi
0x004201F0: mov byte ptr [edi + ecx], 1
0x004201F4: inc esi
0x004201F5: cmp esi, eax
0x004201F7: jl 0x004201DC
0x004201F9: mov esi, 0x195
0x004201FE: lea eax, [edx + 0x18b]
0x00420204: sub esi, edx
0x00420206: cmp esi, eax
0x00420208: jge 0x00420227
0x0042020A: test esi, esi
0x0042020C: jl 0x00420222
0x0042020E: cmp esi, 0x320
0x00420214: jge 0x00420222
0x00420216: mov edi, dword ptr [0x00553080]
0x0042021C: add edi, esi
0x0042021E: mov byte ptr [edi + ecx], 0
0x00420222: inc esi
0x00420223: cmp esi, eax
0x00420225: jl 0x0042020A
0x00420227: add ecx, 0x320
0x0042022D: inc edx
0x0042022E: cmp ecx, 0x4f1a0
0x00420234: jl 0x00420113
0x0042023A: pop edi
0x0042023B: pop esi
0x0042023C: ret
```

## Table pointer and complete translation unit

The resource initializer calls this procedure at VA 0x004180E7. The store at
0x004200F5 writes the allocation result into the four-byte pointer at
0x00553080 in the PE's virtual zero region. The fill at 0x004200FC and
the six band stores reload this same pointer. The menu and race consumers
read it at 0x0040453C and 0x00438341. All ten references target one cell.

Each band establishes the first column before its exclusive upper bound,
clips the column to the 800-pixel width, then adds it to the live table
pointer before applying the row displacement. The 405 rows cover 324,000
bytes. The pinned VC++ compiler reproduces the 349-byte procedure from C.
A null allocator result reaches the first write of palette index 20.
