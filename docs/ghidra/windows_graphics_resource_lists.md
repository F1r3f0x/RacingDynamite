# Windows resource-list lifecycle

Owner: `graphics_resources`, the existing complete production translation unit
`decomp/src/graphics_resources.c`. Semantic names (historical names unknown):

| RVA | Original extent | Interface |
| --- | --- | --- |
| `0x63630` | 39 bytes | `void __cdecl Gfx_InitResourceLists(void *lists, void *counts)` |
| `0x63660` | 75 bytes | `void __cdecl Gfx_FreeResourceLists(void *lists)` |

## Evidence

Authenticated IGN_WIN.EXE SHA-256:
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Identity-first Ghidra metadata, disassembly, pseudocode and caller inspection
are retained in `build/image-resource-release-ghidra.json`. Ghidra defines
only the initializer. Requests for the release helper return errors; these
are not successful function evidence. Its pre-existing FPO inventory records
an authenticated 75-byte extent and exact original SHA-256
`58dc9cd282dab4e4a23fdc99cf5bceb7821c78687e723209b64bcf5315ab7443`.
Independent PE decoding covers every instruction through RET at VA `0x4636AA`.

`build/resource-list-raw-ghidra.json` authenticates both complete raw ranges
and the four initializer caller windows. The original direct calls are
VAs `0x461B68`, `0x461BB1`, `0x461EB4` and `0x462124`, inside inventory
RVAs `0x61A90`, `0x61BA0`, `0x61EA0` and `0x62110`. Executable-section
E8/E9 scanning and instruction-boundary decoding confirm these four calls.
No direct call/jump to the release helper was found; no caller is invented.

## Behavior and source

The initializer stores zero to five consecutive DWORD slots at offsets
0, 4, 8, 12 and 16 of its first argument, then the same offsets of its
second argument. It has no NULL check. Volatile local pointer/count views
preserve store order and access width, including overlapping arguments
and partial writes before faults. These functions establish five-slot
accesses, not complete caller allocation/type ownership for all callers.
Existing image loader offset assertions and descriptor assertions remain.

The release helper reads the current pointer at each of those five offsets,
calling the existing `Gfx_FreeBytes` after each read, and finally frees the
container itself. It neither clears fields nor touches a count array.
Each later slot remains live across preceding free calls. There is no NULL
container guard or duplicate-pointer suppression. `Gfx_FreeBytes` already
implements the observed per-pointer NULL suppression; it is not inlined or
replaced with an alternative allocator. No global, callee correspondence,
public header layout, comparison policy or compiler flag changes are needed.

## Verification and limitations

Pinned VC++ 4.2 compilation of the complete production unit yields both
complete relocation-aware function matches: 39 and 75 bytes, adding 114
matched code bytes. This is ordinary C, without assembly exceptions,
instruction copying, padding or relaxed comparison. The completion workflow
and actual-index commit gate rebuild all production units and protect every
established match. An artifact audit checks unchanged prior runtime bodies,
COMMON storage, authenticated original ranges and caller boundaries.

The loader C-form trials in `build/image-loader-trial1.log` and
`build/image-loader-trial2.log` did not match and were restored; neither
loader gains a match. Resource release reachability, native heap behavior,
complete game linking/layout and executable equality remain unproven.
The remaining Lisa_DrawPerspectiveRows discontiguous-region blocker is
independent and unchanged.
