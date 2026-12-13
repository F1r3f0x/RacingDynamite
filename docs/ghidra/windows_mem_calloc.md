# Authentic Windows Memory Zero-Alloc Subsystem

Target Binary: `Ignition/Ignition/IGN_WIN.EXE`
Target SHA-256: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`

## Subsystem Overview

`Mem_Calloc` (VA `0x0045AFB0`, RVA `0x0005AFB0`) is the memory pool zero-allocator in the Windows engine. It allocates a block of `size` bytes from the requested pool `pool_id` via `Mem_Alloc(pool_id, size)` (`0x0045AE10`), and if the allocation succeeds, zeroes the entire memory buffer using `memset` (compiled to an inline `cld; rep stosd; rep stosb` sequence), before returning the pointer. If the allocation fails, it returns `NULL`.

---

## 1. Mem_Calloc

- **RVA**: `0x0005AFB0` (VA: `0x0045AFB0`)
- **Size**: 67 bytes
- **SHA-256**: `88d0c84044e0246ad43e9f032bb0327d96d08b424dd69478acdf3b46497ef096`
- **FPO Data**: Standard EBP frame (no FPO entry)
- **ABI**: `__cdecl`, `void *Mem_Calloc(int32_t pool_id, uint32_t size)`
- **Fidelity**: EXACT

### Authentic Disassembly

```asm
0x0045AFB0: push ebp
0x0045AFB1: mov eax, dword ptr [esp + 0xc]   ; size
0x0045AFB5: mov ebp, esp
0x0045AFB7: sub esp, 4                     ; local variable: void *ptr
0x0045AFBA: push edi
0x0045AFBB: mov ecx, dword ptr [ebp + 8]    ; pool_id
0x0045AFBE: push eax                       ; size
0x0045AFBF: push ecx                       ; pool_id
0x0045AFC0: call 0x0045AE10                ; Mem_Alloc(pool_id, size)
0x0045AFC5: add esp, 8
0x0045AFC8: mov dword ptr [ebp - 4], eax   ; ptr = eax
0x0045AFCB: test eax, eax
0x0045AFCD: je 0x0045AFEB                  ; if (ptr == NULL) goto exit
0x0045AFCF: pushf
0x0045AFD1: push edi
0x0045AFD2: cld
0x0045AFD3: mov edi, dword ptr [ebp - 4]   ; edi = ptr
0x0045AFD6: xor eax, eax                   ; eax = 0
0x0045AFD8: mov ecx, dword ptr [ebp + 0xc] ; ecx = size
0x0045AFDB: shr ecx, 2                     ; ecx = size / 4
0x0045AFDE: rep stosd                      ; zero dwords
0x0045AFE0: mov ecx, dword ptr [ebp + 0xc] ; ecx = size
0x0045AFE3: and ecx, 3                     ; ecx = size % 4
0x0045AFE6: rep stosb                      ; zero remaining bytes
0x0045AFE8: pop edi
0x0045AFE9: popf
0x0045AFEB: mov eax, dword ptr [ebp - 4]   ; return ptr
0x0045AFEE: pop edi
0x0045AFEF: mov esp, ebp
0x0045AFF1: pop ebp
0x0045AFF2: ret
```
