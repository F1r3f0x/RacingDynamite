# Authentic Windows Menu Background Asset & Node Management

Target Binary: `Ignition/Ignition/IGN_WIN.EXE`
Target SHA-256: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`

## Subsystem Overview

The authentic Windows release manages menu backgrounds via a dedicated linked list of 24-byte (`0x18`) region nodes and an allocated bitmap data buffer loaded from `MenuBkg.dat`.

### State and Global Variables

- `g_menuBackgroundNodeHead` (`0x0047C030`): Pointer to the first `MenuBackgroundNode` in the singly linked list. Initialized to `NULL`.
- `g_menuBackgroundNodeTail` (`0x004BCD4C`): Pointer to the trailing pointer location (initially `&g_menuBackgroundNodeHead`) for O(1) tail insertion.
- `g_menuBackgroundBuffer` (`0x004BCD50`): Pointer to the allocated background pixel buffer (`MenuBkg.dat`, 37,720 bytes). Initialized to `NULL`.
- `g_menuCharRemapTable` (`0x004BCC48`): 256-byte translation lookup table for font character glyph indices. Initialized with identity mapping plus Swedish translation pairs.

### Data Structures

```c
typedef struct MenuBackgroundNode {
    int32_t x;          /* offset 0x00 */
    int32_t x_end;      /* offset 0x04: x + width */
    int32_t y;          /* offset 0x08 */
    int32_t field_c;    /* offset 0x0C */
    int32_t flags;      /* offset 0x10 */
    struct MenuBackgroundNode *next; /* offset 0x14 */
} MenuBackgroundNode;
```

Total size: 24 bytes (`0x18`).

---

## 0. Menu_InitBackground

- **RVA**: `0x00001000` (VA: `0x00401000`)
- **Size**: 233 bytes
- **SHA-256**: `9982a00c913a8a20f3f76800fc90496a66624aa2660ccaf98fa67dec834c7e55`
- **FPO Data**: `cbProcSize=233, cdwLocals=5, cdwParams=0, cbProlog=0, cbRegs=2, fHasSEH=0, fUseBP=0, cbFrame=0` `(233, 5, 0, 556)`
- **ABI**: `__cdecl`, `void Menu_InitBackground(void)`
- **Fidelity**: EXACT

### Authentic Disassembly

```asm
0x00401000: sub esp, 0x14
0x00401003: mov eax, 0xffffffbd
0x00401008: mov byte ptr [esp + 3], al
0x0040100c: push ebx
0x0040100d: mov byte ptr [esp + 4], 0xc1
0x00401012: mov byte ptr [esp + 5], 0xf5
0x00401017: mov byte ptr [esp + 6], 0xc3
0x0040101c: mov byte ptr [esp + 8], 0xc4
0x00401021: mov byte ptr [esp + 9], 0xbe
0x00401026: mov byte ptr [esp + 0xa], 0xd5
0x0040102b: push esi
0x0040102c: mov byte ptr [esp + 0xf], 0xb4
0x00401031: mov byte ptr [esp + 0x10], 0xd6
0x00401036: mov byte ptr [esp + 0x11], 0xbb
0x0040103b: mov byte ptr [esp + 0x12], 0xfd
0x00401040: mov byte ptr [esp + 0x13], 0xbc
0x00401045: xor ebx, ebx
0x00401047: mov byte ptr [esp + 0x15], al
0x0040104b: mov byte ptr [esp + 0x18], bl
0x0040104f: mov dword ptr [0x0047C030], ebx   ; g_menuBackgroundNodeHead = NULL
0x00401055: mov byte ptr [esp + 0x14], 0xc0
0x0040105a: mov byte ptr [esp + 0x16], 0xc2
0x0040105f: mov byte ptr [esp + 0x17], 0xf4
0x00401064: mov dword ptr [0x004BCD4C], 0x0047C030 ; g_menuBackgroundNodeTail = &g_menuBackgroundNodeHead
0x0040106e: push 0x0047C040                   ; "rb"
0x00401073: push 0x0047C034                   ; "MenuBkg.dat"
0x00401078: call 0x00469390                   ; fopen
0x0040107d: add esp, 8
0x00401080: mov esi, eax                      ; esi = fp
0x00401082: test esi, esi
0x00401084: je 0x004010b4
0x00401086: push 1
0x00401088: push 0x9358                       ; 37,720 bytes
0x0040108d: call 0x004692C0                   ; calloc(37720, 1)
0x00401092: add esp, 8
0x00401095: mov dword ptr [0x004BCD50], eax   ; g_menuBackgroundBuffer = eax
0x0040109a: push esi                          ; fp
0x0040109b: push 1
0x0040109d: push 0x9358                       ; 37,720 bytes
0x004010a2: push eax                          ; buffer
0x004010a3: call 0x00469170                   ; fread
0x004010a8: add esp, 0x10
0x004010ab: push esi                          ; fp
0x004010ac: call 0x00469100                   ; fclose
0x004010b1: add esp, 4
0x004010b4: xor eax, eax
0x004010b6: mov byte ptr [eax + 0x004BCC48], al ; identity table initialization
0x004010bc: inc eax
0x004010bd: cmp eax, 0x100
0x004010c2: jl 0x004010b6
0x004010c4: xor eax, eax
0x004010c6: xor ecx, ecx
0x004010c8: mov dl, byte ptr [esp + eax + 9]   ; remap pairs loop
0x004010cc: xor ebx, ebx
0x004010ce: mov bl, byte ptr [esp + eax + 8]
0x004010d2: add eax, 2
0x004010d5: mov byte ptr [ebx + 0x004BCC48], dl ; g_menuCharRemapTable[src] = dst
0x004010db: mov bl, byte ptr [esp + eax + 8]
0x004010df: test bl, bl
0x004010e1: jne 0x004010c8
0x004010e3: pop esi
0x004010e4: pop ebx
0x004010e5: add esp, 0x14
0x004010e8: ret
```

---

## 1. Menu_ClearBackgroundNodes

- **RVA**: `0x000010F0` (VA: `0x004010F0`)
- **Size**: 35 bytes
- **SHA-256**: `424745b22ba97b993ac38438de964fb0b01907fcb81b2efb30d9740579b7a884`
- **FPO Data**: `cbProcSize=35, cdwLocals=0, cdwParams=0, cbProlog=0, cbRegs=0, fHasSEH=0, fUseBP=0, cbFrame=0` `(35, 0, 0, 0)`
- **ABI**: `__cdecl`, `void Menu_ClearBackgroundNodes(void)`
- **Fidelity**: EXACT

### Authentic Disassembly

```asm
0x004010F0: a1 30 c0 47 00        mov eax, dword ptr [0x0047C030]
0x004010F5: 50                   push eax
0x004010F6: e8 25 00 00 00        call 0x00401120               ; Menu_FreeBackgroundNodes
0x004010FB: c7 05 30 c0 47 00 00 00 00 00 mov dword ptr [0x0047C030], 0
0x00401105: c7 05 4c cd 4b 00 30 c0 47 00 mov dword ptr [0x004BCD4C], 0x0047C030
0x0040110F: 83 c4 04              add esp, 4
0x00401112: c3                   ret
```

---

## 2. Menu_FreeBackgroundNodes

- **RVA**: `0x00001120` (VA: `0x00401120`)
- **Size**: 32 bytes
- **SHA-256**: `2e79c118b9b72fcf4e46a37d6dc4c9682319b8c8c4b2f901120d322f14a9cde1`
- **FPO Data**: `cbProcSize=32, cdwLocals=0, cdwParams=1, cbProlog=1, cbRegs=1, fHasSEH=0, fUseBP=0, cbFrame=1` `(32, 0, 1, 257)`
- **ABI**: `__cdecl`, `void Menu_FreeBackgroundNodes(MenuBackgroundNode *node)`
- **Fidelity**: EXACT

### Authentic Disassembly

```asm
0x00401120: 56                   push esi
0x00401121: 8b 74 24 08           mov esi, dword ptr [esp + 8]
0x00401125: 85 f6                 test esi, esi
0x00401127: 74 15                 je 0x0040113E
0x00401129: 8b 46 14              mov eax, dword ptr [esi + 0x14]
0x0040112C: 50                   push eax
0x0040112D: e8 ee ff ff ff        call 0x00401120               ; Menu_FreeBackgroundNodes(node->next)
0x00401132: 83 c4 04              add esp, 4
0x00401135: 56                   push esi
0x00401136: e8 75 82 06 00        call 0x004693B0               ; free(node)
0x0040113B: 83 c4 04              add esp, 4
0x0040113E: 5e                   pop esi
0x0040113F: c3                   ret
```

---

## 3. Menu_AddBackgroundNode

- **RVA**: `0x00001140` (VA: `0x00401140`)
- **Size**: 75 bytes
- **SHA-256**: `fafe9efd96b80dfb58417cb540d1ca9a9d3616378586004d1adb3941f37380ba`
- **FPO Data**: `cbProcSize=75, cdwLocals=0, cdwParams=5, cbProlog=1, cbRegs=1, fHasSEH=0, fUseBP=0, cbFrame=1` `(75, 0, 5, 257)`
- **ABI**: `__cdecl`, `void Menu_AddBackgroundNode(int32_t x, int32_t y, int32_t width, int32_t field_c, int32_t flags)`
- **Fidelity**: EXACT

### Authentic Disassembly

```asm
0x00401140: 53                   push ebx
0x00401141: 6a 01                 push 1
0x00401143: 6a 18                 push 0x18
0x00401145: e8 76 81 06 00        call 0x004692C0               ; calloc(1, 24)
0x0040114A: 8b 54 24 10           mov edx, dword ptr [esp + 0x10] ; arg1: x
0x0040114E: 8b 4c 24 14           mov ecx, dword ptr [esp + 0x14] ; arg2: y
0x00401152: 83 c4 08              add esp, 8
0x00401155: 89 10                 mov dword ptr [eax], edx      ; node->x = x
0x00401157: 89 48 08              mov dword ptr [eax + 8], ecx  ; node->y = y
0x0040115A: 90                   nop
0x0040115B: 8b 5c 24 18           mov ebx, dword ptr [esp + 0x18] ; arg5: flags
0x0040115F: 8b 4c 24 10           mov ecx, dword ptr [esp + 0x10] ; arg3: width
0x00401163: 03 ca                 add ecx, edx                  ; ecx = width + x
0x00401165: 8b 54 24 14           mov edx, dword ptr [esp + 0x14] ; arg4: field_c
0x00401169: 89 48 04              mov dword ptr [eax + 4], ecx  ; node->x_end = x + width
0x0040116C: 8d 48 14              lea ecx, [eax + 0x14]         ; ecx = &node->next
0x0040116F: 89 50 0c              mov dword ptr [eax + 0xC], edx ; node->field_c = field_c
0x00401172: 89 58 10              mov dword ptr [eax + 0x10], ebx ; node->flags = flags
0x00401175: 5b                   pop ebx
0x00401176: c7 01 00 00 00 00     mov dword ptr [ecx], 0        ; node->next = NULL
0x0040117C: 8b 15 4c cd 4b 00     mov edx, dword ptr [0x004BCD4C] ; edx = g_menuBackgroundNodeTail
0x00401182: 89 02                 mov dword ptr [edx], eax      ; *g_menuBackgroundNodeTail = node
0x00401184: 89 0d 4c cd 4b 00     mov dword ptr [0x004BCD4C], ecx ; g_menuBackgroundNodeTail = &node->next
0x0040118A: c3                   ret
```

---

## 4. Menu_FreeBackground

- **RVA**: `0x00001840` (VA: `0x00401840`)
- **Size**: 15 bytes
- **SHA-256**: `89a88e73adbb7a071ca604c76a3eada1dcc0919bea4fcee0d63675710ed3062d`
- **FPO Data**: `cbProcSize=15, cdwLocals=0, cdwParams=0, cbProlog=0, cbRegs=0, fHasSEH=0, fUseBP=0, cbFrame=0` `(15, 0, 0, 0)`
- **ABI**: `__cdecl`, `void Menu_FreeBackground(void)`
- **Fidelity**: EXACT

### Authentic Disassembly

```asm
0x00401840: a1 50 cd 4b 00        mov eax, dword ptr [0x004BCD50] ; eax = g_menuBackgroundBuffer
0x00401845: 50                   push eax
0x00401846: e8 65 7b 06 00        call 0x004693B0               ; free(g_menuBackgroundBuffer)
0x0040184B: 83 c4 04              add esp, 4
0x0040184E: c3                   ret
```
