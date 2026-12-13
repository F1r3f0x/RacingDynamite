# Windows LISA visibility matrix: guarded VC4.2 recovery

Owner `lisa`; complete production TU `decomp/src/lisa3d.c`. This batch affects
`Lisa_BuildVisibilityMatrix`, RVA `0x4b340`, 294 bytes at VA
`0044b340..0044b465`, SHA-256
`9098b334c05e536635536ec9bc0af61e06a1a5bd2b766b04c9b0641da6a7cb3b`.
The authenticated Windows target SHA-256 is
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
No extent, hash, assertion or target bytes were changed.

The project-local Ghidra session called `get_program_info` before successful
`disassemble_function` and `get_function_xrefs`; its target identity matched.
Authenticated PE disassembly independently confirms the operations and caller.
The call at `004492db` in the visibility collector is preceded by a pushed
pointer to its local nine-DWORD matrix (`LEA ECX,[ESP+50h]` at `004492c6`,
`PUSH ECX` at `004492ce`). The caller removes four bytes and reloads the
camera pointer after return. Existing production ownership and cdecl ABI remain.

## Observed arithmetic

The routine loads pitch, yaw and roll as camera doubles at offsets `18h`,
`20h`, `28h`. Separate `FCOS` and `FSIN` operations retain extended x87
values. They are not calls to a modern CRT or GNU builtin. The original
`FXCH` order and duplicate registers matter, including for nonfinite values.
All camera reads precede the first output write, preserving output/camera aliases.

Three values spill to binary64 and are reloaded at their original points:
roll cosine at `0044b378`, pitch-sine times yaw-sine at `0044b38c`, and
pitch-sine times yaw-cosine at `0044b3c7`. Other trig results stay extended
across the `_ftol` calls at `0044b39e`, `0044b3b3`, `0044b3d9`, `0044b3f5`,
`0044b409`, `0044b425`, `0044b437`, `0044b445`, and `0044b457`.
The pinned helper at `0046950c` consumes ST(0), returns signed64 EDX:EAX,
and preserves the lower x87 stack; the caller stores its low DWORD.

Output DWORDs are stored in order. For index 6, the remaining top value is
scaled before the store at `0044b442`. For index 7, `FXCH ST(2); FMULP`
precedes the store at `0044b44e`. After the ninth conversion, `FSTP ST(0)`
discards the remaining value before the last store. These operations remain
explicit in the source; no blanket C double temporary replaces the live stack.
Typed C retains output addressing and stores. Original stack offsets for the
three spills become named double locals; no prologue or instruction blob is copied.

Authenticated typed double operands:

| VA | Little-endian bytes | Value |
| --- | --- | --- |
| `0047ae68` | `0662b70371985cbf` | `-0.0017453292519943333` |
| `0047ae90` | `000000000000d040` | `16384.0` |
| `0047ae98` | `000000000000d0c0` | `-16384.0` |

This assembly exception follows original instructions: VC4.2 represents C
`long double` in eight bytes, so the previous GNU expression form cannot
preserve this stack and its deliberate binary64 rounding points.

## Validation limits

Focused matching compiles the complete production TU with the pinned compiler.
It remains blocked by the unchanged `Lisa_PerspectiveExtendedPrecision`
negative-size assertion; the three old prototype warnings also remain.
No COFF instruction match or runtime acceptance is claimed. Historical visibility
behavioral receipts are retained in `windows_lisa_scene_visibility.md` and are
not reused as byte-match evidence.

Seven routines still require precision recovery: perspective gradients and
rows, visibility collection, and four normal/panorama vertex transforms.
After recovery, inspect the actual complete-TU COFF, constant relocations and
register allocation. Keep every layout assertion and comparison intact.
Production linking, original layout and executable equality remain unfinished.
