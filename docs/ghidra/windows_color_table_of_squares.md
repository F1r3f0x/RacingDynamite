# Windows Color: Color_InitTableOfSquares (0x00402260)

## Binary Provenance

- **Executable**: `Ignition/Ignition/IGN_WIN.EXE`
- **SHA-256**: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`
- **Virtual Address**: `0x00402260`
- **Relative Virtual Address (RVA)**: `0x2260`
- **Byte Size**: `67` bytes
- **FPO Record**: `(67, 0, 0, 262)` -> 67 bytes, 0 locals, 0 parameters, flags 0x0106
- **SHA-256 Digest**: `1e969149395c43987ead4e6aeab054889c05a3358b960ba6b09433a085353e9e`
- **Fidelity**: `EXACT`

## Architecture & Subsystem Role

`Color_InitTableOfSquares` (`0x00402260`) initializes the precomputed table of integer squares used for Euclidean color distance calculation and shading table generation in the software renderer and palette pipeline.
It sets the global pointer `g_tableOfSquares` (VA `0x0047C67C`) to center VA `0x0063ACD0`. The authenticated loop writes 599 DWORDs at `0x0063A824`..`0x0063B17F`; the original allocation bounds are unknown. The current source retains 601 DWORDs with center index 300; that source extent does not establish the original allocation size.
Byte-channel differences range between `-255` and `+255`. The published center permits signed integer indexing without runtime bounds checks or multiplication:
`table[delta] = delta * delta` for all `delta` in `[-299, 299]`.

### Behavior

1. Guard check: if `g_tableOfSquares` already points to the table center (`&s_tableOfSquaresStorage[300]`), returns immediately.
2. Sets `g_tableOfSquares = &s_tableOfSquaresStorage[300]`.
3. Iterates index `i` from `0` to `299` (300 iterations):
   - Computes `sq = i * i`.
   - Stores `g_tableOfSquares[i] = sq`.
   - Reloads the global pointer and the published positive entry, then stores that observed value at the negative index.
4. Returns to caller.

### Global State

- `g_tableOfSquares` (VA `0x0047C67C`): pointer to center of table of squares (VA `0x0063ACD0`).
- Current private source storage: 601 DWORDs, centered at index300. Its interior-reference placement equation is documented in [the current matching evidence](windows_color_square_center_matching.md). It is not proof of original allocation bounds. The observed original written range lies in the `.data` virtual zero-fill tail.

### Signature

```c
void Color_InitTableOfSquares(void);
```

### Parameters & Calling Convention

- Calling convention: `__cdecl`
- Parameters: none (`void`)
- Return value: none (`void`)
