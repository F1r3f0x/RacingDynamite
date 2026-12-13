# Windows Menu: Menu_InitModelData (0x00402980)

## Binary Provenance

- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Virtual Address**: `0x00402980`
- **Relative Virtual Address (RVA)**: `0x2980`
- **Byte Size**: `19` bytes
- **FPO Record**: `(19, 0, 0, 0)` -> 19 bytes, 0 locals, 0 parameters, flags 0
- **SHA-256 Digest**: `e818861cba489ae87d009c928d4793ce38f110d0e8c2a0d0a737d993851d36c0`
- **Fidelity**: `EXACT`

## Architecture & Subsystem Role

`Menu_InitModelData` (`0x00402980`) dynamically allocates the primary 352-byte (`0x160`) memory block for menu model objects and stores the pointer into `g_menuModelObjects` (`0x004BE570`).

### Disassembly

```x86asm
00402980  push 0x160                      ; size = 352 bytes
00402985  call 0x004694B0                 ; operator_new / Crt_New
0040298A  add  esp, 4
0040298D  mov  dword ptr [0x004BE570], eax ; g_menuModelObjects
00402992  ret
```

### Signature

```c
void Menu_InitModelData(void);
```

### Parameters & Calling Convention

- Calling convention: `__cdecl`
- Parameters: none (`void`)
- Return value: `void`

The 2026-10-30 resource integration restores the actual `Crt_New(0x160)` call
in place of the earlier plain `malloc` boundary. RVA694B0 always requests
new-handler mode1; see [CRT policy](windows_crt_heap_policy.md) for its recovered
retry behavior and explicit DEV-015 raw-heap limitation. The focused menu
emulator models this boundary; the resource native probe executes the actual
constructor and recovered policy in each of three resource profiles.
