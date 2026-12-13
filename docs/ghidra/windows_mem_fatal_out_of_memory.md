# Windows Authentic Memory: Fatal Out-of-Memory Handler

Target: `Ignition/Ignition/IGN_WIN.EXE`
Preferred base VA: `0x00400000`

## 1. Binary Provenance & Extents

The authentic standard Windows release PE executable contains a dedicated error handling routine at VA `0x00446560` (RVA `0x46560`):

| Function | RVA / VA | Size | FPO Record | SHA-256 Digest |
|---|---|---:|---|---|
| `Mem_FatalOutOfMemory` | `0x46560` / `0x00446560` | 24 bytes | `(24, 0, 0, 0)` | `d67507f1d650dd10251fa4cfb545ea6cca9cd7daf5d29340e70494a7c6fd5de5` |

The routine uses standard `cdecl` calling convention with no arguments, allocates no local frame (`fUseBP = 0`), and requires one base relocation at offset `+0x01` (RVA `0x46561`) pointing to the error message string at VA `0x004997B0`.

## 2. Disassembly & Algorithmic Breakdown

Signature:
```c
void Mem_FatalOutOfMemory(void);
```

Disassembly:
```x86
0x00446560:  push     0x4997b0        ; "Out of memory, please refer to the manual!\n"
0x00446565:  call     0x45b5c0        ; Log_Printf
0x0044656A:  add      esp, 4
0x0044656D:  push     1
0x0044656F:  call     0x4697e0        ; exit
0x00446574:  add      esp, 4
0x00446577:  ret
```

C89 Implementation:
```c
/*
 * @original Mem_FatalOutOfMemory (IGN_WIN.EXE @ 0x00446560, mem.c)
 * @fidelity EXACT
 */
void Mem_FatalOutOfMemory(void) {
    Log_Printf("Out of memory, please refer to the manual!\n");
    exit(1);
}
```

## 3. Callers & Usage

The executable contains 44 direct `call 0x00446560` instructions throughout `.text`, invoked immediately after NULL-checks on heap/pool memory allocation results across:
- Vehicle preview / model chunk loaders (`0x00418BC3`, `0x00418D24`, `0x00418E4F`, `0x00418EFF`, `0x00419069`, `0x00419134`, `0x00419217`)
- Texture and track mesh allocations (`0x00419B0F`, `0x00419BA2`, `0x00419C4F`, etc.)
- Audio buffer allocations and system resource initialization

## 4. Verification Plan

1. Integrate prototype `void Mem_FatalOutOfMemory(void);` into `decomp/include/mem.h`.
2. Implement in `decomp/src/mem.c`.
3. Export symbol in `tools/build_decomp.py` and `tools/verify_matching.py`.
4. Validate in `tools/verify_mem_fatal_oom.py`:
   - Inspect original PE bytes, SHA-256 digest, FPO record, and relocation.
   - Run 30+ differential Unicorn emulation trials against `IGN_WIN.EXE` and validation DLL intercepting both `Log_Printf` and `exit` calls to certify exact format string and exit status `1` parity across various initial register states.
5. Audit with `verify_fidelity.py` and synchronize `database/decomp.db`.
