# Windows Lisa dynamic-object grid insertion

The authentic Windows `IGN_WIN.EXE` SHA-256 is
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`,
with image base `0x00400000`. Local Ghidra MCP identifies the function at VA
`0x00446EB0`, RVA `0x46EB0`. Its 125-byte FPO extent has record
`(125, 0, 1, 5131)` and SHA-256
`b52a90f35aa97515145331756bbc35b9c8c68c137e53dd4c77f078b94ff08649`.
The unreconstructed weather initialization at RVA `0x1CEA0` calls it.

The one-argument cdecl routine returns zero. A descriptor with runtime state 1
is left unchanged. Otherwise it copies three low 16-bit parameters and three
position DWORDs into the existing 42-byte spatial object, computes the grid
cell from X and Z divided by 256 with truncation toward zero, marks the
descriptor active, and prepends the object to the existing grid-cell list.
The index multiplication and address calculations wrap as 32-bit x86 arithmetic.
The descriptor, spatial object, grid-column count and grid-cell pointer are the
existing Lisa-owned storage; no alternate grid is introduced. The original
reads, writes and partial-fault order remain relevant when these inputs alias.

The focused verifier compiles the whole Lisa module and compares the original
and C bodies in Unicorn across negative and boundary coordinates, wrapped
indices, inactive and null inputs, descriptor/object/cell aliases and guard-page
faults. It compares the full arena, ordered writes, faults, saved registers and
cdecl stack state. This is bounded component emulation, not native movement,
linked instruction equality, weather initialization, or a playable game.
