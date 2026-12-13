# Windows transformed composited quad command

Target is the authentic `Ignition/Ignition/IGN_WIN.EXE`, SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`,
preferred base `0x400000`. Ghidra is reachable; its active authentic target is
the user-provided assumption, not an independent identity verification.

## Provenance and layout

RVA `0x55648`, VA `0x455648`, has a complete 631-byte, 171-instruction
straight-line body ending with POP EDI / RET at `0x4558BD..BE`; exclusive end
is `0x4558BF`. SHA256 is
`82f92a8c9647b0eeb392f77b9b6ecdda0df77a88d61e040632987d9af91beae8`.
Opcode 7's table target `0x44F1A1` calls this body then rejoins the dispatcher.
The only two child calls, at `0x45583D` and `0x4558B7`, target the complete
composited triangle parent `0x44FF60`. Original source filename and compiler
are unknown. No DOS address or ABI is used.

The original private input is ESI, pointing to a 20-byte packet: opcode at 0,
source pointer at 4, matrix pointer at 8, X/Y translation words at 12/16.
EDI is saved and restored; other scratch register outputs are not a C ABI.
DEV-007 adapts that input to a typed C pointer. It does not claim private
scratch GPR/flags or fault-stack equality.

The 32-byte source is origin X/Y at 0/4, U-left/V-top/U-right/V-bottom at
8/12/16/20 and texture/lookup page pointers at 24/28. The 16-byte matrix
contains U-axis X/Y and V-axis X/Y coefficients. Signed multiplication extracts
product bits 16..47, with modulo-32 negations/additions and no clamp. The
corner basis uses differences of the source U/V bounds; translations are
added to each corner. Screen vertices use the existing 8.8 triangle layout.

Lisa uniquely owns 56-byte work at `0x4BA430..467`: four vertices, V-top,
V-bottom, U-left, U-right, lookup pointer, texture pointer. A distinct 64-byte
temporary at `0x4BA468..4A7` contains a 40-byte composited command plus three
inline UV pairs. Both ranges are initially all zero in the original PE.
The temporary opcode is never assigned by this handler. Its UV pointer is
published twice as the interior address `0x4BA490`; this relocation must be
normalized precisely in comparisons. No other state or caller pointer may
be hidden by pointer normalization.

Corners A/B/C/D generate triangles A-B-C and B-C-D. Their UV pairs are
`(left,top),(right,top),(left,bottom)` and
`(right,top),(left,bottom),(right,bottom)`. Six source attributes publish
before matrix access. Complete work is transformed before any translation
read; translations are reread per component. Each triangle packet publishes
all fields in original order before calling the actual existing child.
There are no invented null guards, blend formulas or substitute children.

## Validation scope

Five original-only emulator observations independently confirmed corners,
UV pairs, untouched opcode and two actual child calls for identity, rotation,
reflection, shear and collapsed transforms. These observations establish no
rebuilt C or native parity by themselves.

`uv run tools/verify_lisa_quad.py` compiles the complete Lisa module as strict
32-bit C89 and compares 104 original/C differential roots: 67,216 ordered
access/publication events and 12 memory faults. The native contract compares
106 pairs, including 14 actual access violations. The two additional native
cross-page first reads measure the known Unicorn 2.1.4 protection gap
separately. Identity, rotation, reflection, shear, collapsed axes, clipping,
large signed products, origin negation wrap, RAM aliases and persistent
shared scratch are covered; every normal root executes both real triangles.
The temporary opcode is seeded to different values and remains untouched.

Native execution uses real original CRT/table initialization, HIGHLOW
relocation of the original and forced DLL relocation, owned worker contexts
and normal return/exception observation without assembly or instruction
patches. It compares the whole 1 MiB caller arena and selected parent/child
state, normal original EDI/stack, C ABI saved registers and x87 control/tag.
Only the verified inline UV address and existing dispatch label encodings
are normalized. Caller workspace addresses and ordinary valid viewport
initialization are explicit fixtures. Arbitrary module aliases/concurrency,
allocator layout, and private fault GPR/flags/stack equality remain outside
this contract.

The registry includes compilation/emulation/native evidence for RVA 0x55648.
Shared completion performs the current suite, audit and synchronized export;
its immutable reports and snapshot are the integration evidence. This is
component validation, not a playable executable or instruction match.

The complete dispatcher, other handlers, scene/frame integration and native
whole-game startup, menus, rendering, input, audio and representative races
remain unverified. Provisional behavior-validation compilers do not establish
original compiler identity, raw/instruction equality or linked matching.

## VC4.2 code and writable data

The quad handler executes eight signed one-operand IMULs. The first is
at 0x455686 and the last at 0x455733. Each moves DX into AX and rotates
EAX by 16 to select product bits 16 through 47. VC4.2 produces the same
bits with signed multiplication and SHRD. Keeping each UV extent in a
volatile 32-bit local prevents this compiler from widening the shared operand
and issuing four calls to the CRT multiply helper. The four vertex
translations and both three-vertex packet copies are straight-line in
the original. The only calls are the two triangle submissions.

The shaded dispatch bank ends at VA 0x4BA41C. The next 140 bytes are
file-backed writable zeroes with no base relocations. From the start
of this span, the shaded width pair is at offset 0, shaded line steps
at 8, quad work at 20 and the temporary packet at 76. The owner
addresses all fourteen DWORD offsets of the quad work in 66 relocated
instructions. At 0x4557C9 and 0x455843 the handler loads the temporary
packet base into ESI; its UV member at offset 40 is computed from that
base. The separate VC4.2 global definitions insert four padding bytes
before the vertices. The typed producer checks the four original
offsets and the complete extent.
