# Windows Authentic Race: Race_InitTrackSegments (Track Segment Table Initialization)

Target: `Ignition/Ignition/IGN_WIN.EXE`
Preferred base VA: `0x00400000`

## 1. Binary Provenance & Extents

The authentic standard Windows release PE executable contains the track segment properties table initialization routine in `.text`:

| Function | RVA / VA | Size | FPO Record | SHA-256 Digest |
|---|---|---:|---|---|
| `Race_InitTrackSegments` | `0x1B360` / `0x0041B360` | 150 bytes | `(150, 0, 0, 5131)` | `b256cd74b4cc5bae9c457874738a7ba2fc60bcc97c468ea9b3f7633d9aad78a2` |

The routine allocates no stack frame (`locals = 0`), preserves `EBX`, `ESI`, `EDI`, and `EBP`, takes no arguments (`params = 0`), and returns via `pop ebp; pop edi; pop esi; pop ebx; ret`.

## 2. Disassembly & Algorithmic Breakdown

```assembly
0041B360:  push    ebx
0041B361:  mov     eax, [0x54f9cc]    ; g_pActivePLC (loaded track placed objects/segments)
0041B366:  push    esi
0041B367:  push    edi
0041B368:  push    ebp
0041B369:  mov     ecx, [eax]         ; count = g_pActivePLC[0]
0041B36B:  lea     eax, [ecx + ecx*2] ; count * 3
0041B36E:  mov     ecx, [0x55307c]    ; g_raceMemoryPool (allocation pool id)
0041B374:  shl     eax, 2             ; eax = count * 12 bytes
0041B377:  xor     esi, esi           ; i = 0
0041B379:  push    eax                ; size = count * 12
0041B37A:  push    ecx                ; pool = g_raceMemoryPool
0041B37B:  call    0x45afb0           ; Mem_Calloc(pool, count * 12)
0041B380:  mov     [0x552e40], eax    ; g_TrackSegmentTable = allocated buffer
0041B385:  mov     eax, [0x54f9cc]
0041B38A:  add     esp, 8
0041B38D:  xor     edx, edx
0041B38F:  cmp     [eax], edx         ; cmp count, 0
0041B391:  jle     0x41b3f1           ; if count <= 0 return

; Loop over each 20-byte record in g_pActivePLC
0041B393:  xor     ecx, ecx           ; table_offset = 0
0041B395:  mov     edi, 0xfff         ; mask = 0x0FFF
0041B39A:  mov     eax, [0x54f9cc]
0041B39F:  mov     ebp, [0x552e40]
0041B3A5:  add     ecx, 0xc           ; table_offset += 12
0041B3A8:  add     edx, 0x14          ; plc_offset += 20
0041B3AB:  inc     esi                ; i++
0041B3AC:  mov     ebx, [eax + edx - 0xc] ; val = plc_record.attribute_dword (offset 8)
0041B3B0:  mov     eax, ebx
0041B3B2:  and     eax, 0xf000        ; mask bits 12..15
0041B3B7:  shr     eax, 0xc           ; field 0 = (val >> 12) & 0x0F
0041B3BA:  mov     [ebp + ecx - 0xc], eax ; g_TrackSegmentTable[i*3 + 0] = field 0
0041B3BE:  mov     eax, ebx
0041B3C0:  shr     ebx, 0x18          ; field 2 = val >> 24
0041B3C3:  and     eax, 0xff0000      ; mask bits 16..23
0041B3C8:  shr     eax, 0x10          ; field 1 = (val >> 16) & 0xFF
0041B3CB:  mov     ebp, [0x552e40]
0041B3D1:  mov     [ebp + ecx - 8], eax ; g_TrackSegmentTable[i*3 + 1] = field 1
0041B3D5:  mov     ebp, [0x552e40]
0041B3DB:  mov     [ebp + ecx - 4], ebx ; g_TrackSegmentTable[i*3 + 2] = field 2
0041B3DF:  mov     eax, [0x54f9cc]
0041B3E4:  and     [eax + edx - 0xc], edi ; plc_record.attribute_dword &= 0x0FFF
0041B3E8:  mov     eax, [0x54f9cc]
0041B3ED:  cmp     [eax], esi
0041B3EF:  jg      0x41b39a

0041B3F1:  pop     ebp
0041B3F2:  pop     edi
0041B3F3:  pop     esi
0041B3F4:  pop     ebx
0041B3F5:  ret
```

## 3. Live PLC and table accesses

The stage loader at VA `0x00418BE0` calls this routine before continuing stage initialization. Allocation uses the entry count. The comparison at `0x0041B38F` uses the current PLC after the allocator returns, and the loop comparison at `0x0041B3ED` reads the current count again. Each output store uses the current table pointer. At `0x0041B3E4` the routine masks the word in memory after the three stores. For example, if the output begins at the packed input word, the first decoded field survives this mask.

The [reviewed C loop](../../decomp/src/race.c) uses the signed live count
after the wrapping allocation request. It doesn't check the destination
for null. A positive count and null result fault on the first output store.
A count that becomes zero before the loop skips every store.

The [comparison](../../tests/race_loading/loading.py) exercises redirected
storage, overlapping records, changing counts and partial writes at a page
boundary. The [native caller](../../tests/race_loading/caller.c) checks a
two-record placement buffer with a real allocation pool. These tests do
not validate arbitrary malformed track assets or recovery from faults.

## Historical compiler schedule

The prior C loop emitted 150 bytes. Its first table-pointer load followed
the independent 12-byte offset increment. Nine instruction bytes differed.
Complete-owner trials with separate source and destination cursors, volatile
pointer views, typed records and reordered expressions retained a scheduling
difference. Compiling the same C loop with /G3, /G4 or /G5 also retained all
nine differences.

The retired assembly exception reproduced the original pointer loads and offset
advances in order. The named offsets count DWORDs from the PLC base and
from each output record. After the allocator returns, the loop tests the
current signed count before touching its output. The comparison covers all
150 bytes, including the allocator call and each global reference. Ghidra
reports one incoming call at 0x418BE0 in the authenticated Windows image.
