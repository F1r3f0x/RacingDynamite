# Windows flat scene triangle dispatch

The authoritative `IGN_WIN.EXE` SHA-256 is
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`,
with preferred base VA `0x00400000`. Original translation-unit names are not
recovered. FPO extents and instruction hashes are:

| RVA / VA | Size | SHA-256 |
| --- | --- | --- |
| `0x4B770` / `0x0044B770` | 513 | `7f2a02cd171d5238b049fc23d64fe1a0f5da0407471169a88e24c5d6962bdf99` |
| `0x4B980` / `0x0044B980` | 527 | `b65f0fa68db91ea872ea0ef8571d05bf4a8cb264d352445c99f53e974bc5351c` |

Fresh read-only Ghidra xrefs place these zero-argument routines in dispatch
slots VA `0x0049C91C` and `0x0049C920`. Both inspect the three projected
vertices against the fixed-point clip bounds, compute wrapped signed winding
with the existing orientation mask, and require wrapped depth sum greater than
600. Accepted triangles write their distinct 48-byte and 56-byte packets into
the existing command stream and depth buckets; both advance the live polygon
pointer by 20 bytes. Original packet fields, untouched words and ordering are
preserved within the tested scope.

Managed differential checks compare 384 original/production calls across
clipping, winding, depth thresholds, signed wrapping and packet/polygon alias
cases, including ordered stores, preserved registers and complete test memory.
These are component checks; invalid-pointer faults, arbitrary aliases, other
scene handlers and native game acceptance remain unproven. Native executable
startup, interactive menus, controls, presentation, audio/music and races still
require integration; DEV-016 and DEV-017 remain open.
