# Windows dynamic-object constructor

## Radius rounding

The [two C routines](../../decomp/src/lisa3d.c) both request an automatic
radius when the low 16 bits of the input radius are all ones. They first
compare the signed, wrapped sum of the absolute coordinates with the
largest length so far. A negative sum after overflow can skip the square
root entirely. An empty mesh retains the initial maximum of −1000, which
becomes 0xFC18 in the object.

The two routines add the squares in different orders. Creation adds X
and Y first, replacement adds X and Z first. For vertex (496967, 836859,
8357), the [Windows comparison](../../tests/object_radius/radius.py)
at 24-bit x87 precision with rounding to nearest gives 973334 and 973333
respectively after square root and integer conversion. Only the low 16
bits reach the radius field. The example demonstrates sensitivity to the
control word. It does not establish which tracks use those coordinates.

The [creation review](../../tracking/behavior/0x46d90.json) covers slot
exhaustion, ordered field writes and descriptor overlap. The
[mesh review](../../tracking/behavior/0x47070.json) checks that replacing
a mesh leaves the existing grid link and runtime state intact for separate
records. Both cover selected faults and masked precision and rounding modes
with the pinned conversion helper. The [native skid test](../../tests/object_radius/caller.c)
exercises creation and the [point particle](../../tests/point_particle/caller.c)
exercises replacement with explicit radius zero. The tests exclude
arbitrary aliases, unmasked floating-point traps and visual clipping.

## Historical constructor review

> Byte-matching update (2026-11-06): the current [VC4.2 foundation recovery](windows_lisa_vc42_foundations.md) uses documented x87 instruction blocks for the affected calculations. The complete LISA unit remains blocked by its retained precision guard. Modern-compiler execution results below are historical and do not validate the current source or establish byte matches.

## Provenance and ownership

`IGN_WIN.EXE` SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`,
image base `0x00400000`, supplies RVA `0x46D90`, VA `0x00446D90`.
The complete 285-byte FPO extent has SHA256
`5138ea38cefc534dabee6dc9e3b7f044b3862c27c0cb67a0ff5690ba58333900`.
The verifier checks the target, extent, FPO seven-argument metadata, complete
disassembly and sole call to VA `0x0046950C`. Ghidra MCP was responding on
2026-10-30. Its active authentic program is the user's operating assumption;
reachability is not an automated program-identity check.

The constructor belongs to the direct C89 Lisa module, beside its independently
validated allocator `Lisa_InitSpatialGrid`, RVA `0x46CA0`. It reuses the physical
free-slot cursor VA `0x0063C5E8`; there is no duplicate object state. Existing
allocator instructions and allocation/stride tests establish **42 bytes**, not
48. The preceding informal handoff's 48-byte hypothesis was wrong. The packed
C declaration expresses verified bytes without establishing whether the original
compiler used packing1, packing2 or another declaration technique.

## Public contract and byte layout

The cdecl call has seven DWORD stack slots: descriptor, mesh, auxiliary pointer,
option A, option B, radius, option C. Options/radius use only their low WORDs.
The standard menu initializer at RVA `0xCA60` calls this body for eleven menu-car
descriptors with `(descriptor, mesh, 0, 0, 0, -1, 0)`. The old nine-argument DOS
declaration in `main.h` is removed; unmigrated DOS callers in `main.c` are outside
the Windows production build and still require independent recovery.

| Record offset | Bytes | Verified content |
| --- | ---: | --- |
| 0 | 4 | Self pointer |
| 4 | 4 | Mesh pointer |
| 8 | 4 | Auxiliary pointer |
| 12,16,20 | 4 each | Descriptor position X/Y/Z DWORDs |
| 24,26,28 | 2 each | Descriptor parameter X/Y/Z low WORDs |
| 30,32 | 2 each | Option A/B |
| 34 | 2 | Explicit or computed radius |
| 36 | 2 | Option C |
| 38 | 4 | Zeroed spatial link; unaligned DWORD |

The caller descriptor is32 bytes: object back-reference at0, positions at4/8/12,
parameter DWORDs at16/20/24, and zeroed runtime state at28. Names of the three
parameter words, three options and spatial-link meaning remain provisional;
offsets, widths and accesses are verified. The mesh prefix is signed count at0
and opaque DWORD at4, followed by twelve-byte signed XYZ vertices. Static size/
offset assertions protect the production layout.

The cursor is dereferenced without checking NULL. A slot value `0xFFFFFFFF`
returns-1 without advancing or touching descriptor/mesh/record. Success advances
the global cursor before all other writes, publishes the self/mesh/auxiliary
pointers, copies the descriptor fields in the original live read/write order,
sets the back-reference and zero fields, and returns0. There is no allocation,
validation, NULL guard or invented successful game dependency. Descriptor/record
overlap is retained using named volatile fields and explicit load ordering.

## Radius and floating point

Radius lowWORD `0xFFFF` triggers automatic radius. The maximum starts at-1000;
nonpositive vertex counts therefore store WORD `0xFC18`. For each vertex the
original computes wrapped unsigned absolute magnitudes and a wrapped sum, then
interprets that L1 sum as signed32. Only a sum greater than the current maximum
enters the x87 path. Preserve this overflow filter, including `INT_MIN` behavior.

The actual instruction order evaluates `(x*x + y*y) + z*z`, then `FSQRT`.
The39-byte helper at VA `0x0046950C`, SHA256
`d0a2aca68648a0ae9d5cbfae1b276d4a64d4f797fc0c60f28b64096cdfa3148c`,
saves CW, forces truncation, stores a signed64 integer with `FISTP`, restores CW
and returns EDX:EAX. The caller compares only signed EAX, updates the maximum
only if larger, then stores only its low WORD. This is verified `_ftol` behavior,
not an imported memcpy or a modeled successful conversion callback.

Production C uses explicit uint32 wrapping, long-double x87 arithmetic and a
signed64 conversion followed by low32 comparison. GCC's existing whole-Lisa
C89 validation flags select387, disable SSE/reassociation/reciprocal transforms,
preserve rounding and emit native `FSQRT`. No handwritten assembly is added.
The original toolchain remains unidentified; this is the established provisional
behavior compiler, not proof of original packing, compiler version or codegen.
`EXACT` denotes the intended preserved routine behavior; raw/instruction/linked
equality is not established and is not recorded as passing.

## Fresh validation contract

Run `uv run tools/verify_lisa_dynamic_object.py --record`. The registered contract
compiles the complete production Lisa translation unit directly and links a
focused validation DLL. It does not extract the function or construct a playable
game executable. Original execution includes the actual285-byte body and actual
conversion helper with no successful game-child substitutes.

Differential emulation compares2,028 pairs over all12 masked x87 precision/
rounding modes. Each compares the complete64KiB caller arena, cursor, return,
ordered writes, caller stack arguments, cdecl stack/nonvolatile registers and CW/
empty x87 stack. Cases include explicit/high-bit WORD arguments, exhaustion with
otherwise invalid descriptor contents, empty/negative counts,3-4-5 geometry,
WORD truncation, zero/signed extremes, overflow-filter rejection,95 deterministic
vertex fixtures,43 descriptor/record overlaps at two-byte offsets and20 page
guard placements.216 fault cases compare actual invalid access and preceding
write prefixes. Independent explicit42-byte record, empty radius and3-4-5 checks
supplement original/rebuilt agreement.

Native Windows compares1,788 pairs: all nonguard fixtures in the same12 modes.
The original image is HIGHLOW relocated to `0x30000000`; reserving the rebuilt
DLL's preferred base forces loader relocation. Real function-pointer calls use
the same64KiB fixture and compare every byte, return/cursor and caller CRT FP
control, with independent empty and3-4-5 radius checks. Original private `_ftol`
executes on hardware; the host supplies only input/storage and real OS loading.
The archive preserves the DLL, native probe, generated cases, stdout, command/
host/compiler manifest. This native check does not record hardware entry counters
or independently check raw CW/GPR registers; those belong to emulation scope.

Full124-contract completion, fidelity audit, synchronized exports and staged
gate are required before the feature is committed. Compilation, emulation and
native evidence remain separate. No instruction or linked equivalence is inferred.

## Remaining work

Native guard/fault behavior, arbitrary pointer/global/mesh aliases, original
parameter/private-stack aliasing, unmasked exceptions/FPSW/traps, concurrency and
other untested malformed states remain unproven. C trailing vertex storage is
the checked32-bit validation ABI; it is not a portable modern object API.
No original compiler identity or Windows95 compatibility claim is made.

This closes one dependency of menu resource initialization. RVA `0x47280` and
children `0x475C0`, `0x47FB0`, `0x481F0`, then outer `0xCA60` remain pending.
Complete startup, native frontend/menu input and presentation, music/audibility
and representative playable races remain outstanding. The previously validated
offscreen script-player scene does not satisfy that game acceptance checklist.
