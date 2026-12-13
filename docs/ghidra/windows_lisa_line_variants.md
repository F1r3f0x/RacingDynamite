# Windows scene two-vertex packet variants

The original `IGN_WIN.EXE` SHA-256 is
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`;
its preferred image base is `0x00400000`. Original source names are unknown.
The authenticated FPO extents and instruction-byte hashes are:

| RVA / VA | Size | SHA-256 |
| --- | --- | --- |
| `0x4D3A0` / `0x0044D3A0` | 203 | `d1e29b263ee23d218996c021a1285576c11e2b30221f6c55804390ba6f1424f8` |
| `0x4D470` / `0x0044D470` | 209 | `ffd27bea9043ad2622fefe9be7e09bc743b824783fcb65fd2e731ae5e4a6b0af` |

Fresh read-only Ghidra xrefs identify dispatch slots VA `0x0049C90C` and
`0x0049C914` respectively. Both no-argument handlers read the shared polygon,
two vertices and command cursor, and insert a packet into the shared depth
bucket when wrapped signed `z1 + z2 > 400`. Their weighted depth, signed object
option, clamping and ordered link stores follow the adjacent recovered line
handler. The first writes a 36-byte packet and advances the polygon by 16 bytes;
the second writes a 40-byte packet containing three source payload words and
advances by 24 bytes. Unwritten packet words remain untouched.

Managed differential tests execute the actual Windows and production bodies
with ordered-write, memory, register, threshold, depth-wrap and packet/polygon
alias comparisons. Their scope is bounded: invalid-pointer faults and arbitrary
aliases, other scene handlers and native game acceptance remain unproven. The
real executable, interactive menus, input, presentation, audio/music and races
still require integration; DEV-016 and DEV-017 remain open.
