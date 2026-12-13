# LISA visibility and culling constants

The authenticated image stores four binary64 values at VA 0x47AE40 followed
by two binary32 values at 0x47AE60. The contiguous span is 40 bytes. The
original orthographic traversal at RVA 0x48C30 and visibility collector at
0x48E70 both multiply by 0.01 to index the visibility template. The collector
also uses the next double to convert camera rotation to radians. Its emitted
complete body still differs. The 572-byte orthographic traversal matches
after resolving both references to the first member.

| Original VA | Type | Value | Observed use |
|---|---|---:|---|
| 0x47AE40 | binary64 | 0.01 | Visibility template indexing |
| 0x47AE48 | binary64 | 0.0017453292519943333 | Convert camera angle to radians |
| 0x47AE50 | binary64 | -256 | Scale the signed projection denominator |
| 0x47AE58 | binary64 | 1000 | Project camera-space clipping corners |
| 0x47AE60 | binary32 | 1000 | Stored cell with no HIGHLOW reference found |
| 0x47AE64 | binary32 | 262144 | Scale the normalized clipping-plane normals |

The function at RVA 0x49470 uses offsets 0, 8, 16, 24 and 36. Ghidra reports
the name Lisa_CullObjects. Whole-function disassembly shows four cacheable
side-plane normals and three trigonometric inputs. A fifth zero vector feeds
the camera-origin conversion. The final object tests use four side equations.
Its original data use authenticates these offsets independently of the current
source implementation. The original HIGHLOW scan and Ghidra caller reads also
cover the two existing consumers. Their compiled field references and actual
linked operands are checked alongside the readonly payload.
