# Windows random triangle particle handler

Owns race RVA `0x2FC80`, complete1652-byte extent VA0042FC80..004302F3.
The sole direct caller is the particle gateway34190 at4341D7 (type5).
Authenticated Ghidra get_program_info preceded disassembly, decompilation and
caller/data queries; artifacts build/random-sprite-ghidra.json and
build/random-sprite-data-ghidra.json. The target SHA256 is
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.

The handler snapshots positions, velocities, drag/gravity, angles, angular steps,
material, child variant, mode, age and lifetime before any calls. On age0 it
writes3 vertices and2 opposite-winding primitive15 faces into the canonical
800-byte geometry record at528800+slot*800. The new84-byte type is the consumed
prefix, not new backing. Faces are20 bytes and begin at44 and64; the final word
of each is the cached particle+3C material. Five real RNG calls determine the
vertices, using live x87 arithmetic and the real CRT conversion.

Modes0/1 test RNG>.85; other modes do not draw that random value. Both use the
existing100-byte scratch639330 and real25-DWORD publisher34380, leaving scratch
+5C/+60 stale. Mode0 sets variant+4, step409, lifetime19, frames498118. Mode1
sets variant7, step256, lifetime28, frames4982A8. Its successful publication
can draw another RNG and call the actual nine-word spatial sound interface
(bank0, group2, sample8, loops0, volume16384, frequency0, priority0, X, Z).
The probability test is RNG*24<2 (native C0 also accepts unordered).

The seven mutable rectangles at4982A8 are the consumed view: type1 consumer
2E2E0 reads frame/1024 before advancing frame; frame0, step256, lifetime28
reach rows0..6. The112-byte view has no overlapping configured symbol and
makes no claim about the following allocation boundary. Numeric rectangles
are64-pixel cells: four across row0 then three across row64. Existing
frames498118 remain canonical.

Distinct readonly doubles at47A1C0..47A20F are5,8,-5,4,.85,1,1024,24,2,1/1024.
The36-byte diagnostic at499420 includes its NUL. These are semantic initializers,
not copied instructions. Native operands bind each correspondence.

Each cached angle adds its step with32-bit wrap, then subtracts3686400 once
if greater, then adds3686400 once if negative. Equality stays3686400; this is
not modulo. Descriptor fields use signed division by1024 and fresh canonical
base reads. The real move/grid call precedes cached motion integration. Drag
remains live on x87 across the first actual _ftol; cached Z uses that retained
operand. Cached vertical velocity adds gravity. Age increments with wrap;
expiration calls real hide and clears type before publishing cached fields.

Scoped assembly preserves the live x87 RNG return, arithmetic/FCOMP/FNSTSW,
retained drag operand and nine-slot sound construction without intermediate
binary64/binary32 rounding or floating stack residue. No opcode blobs or
assembly comparison-direction substitutions are used. GPR allocation and
complete source extent remain subject to strict byte comparison.

Validation uses `/tmp/probe-random-sprite.py` against fresh complete production
objects and authenticated original code, with all original executable sections
erased from the source engine. Nine actual functions across six complete units
execute: this handler, mesh setter, mover, grid update, hide, FTOL, publisher,
unit RNG and CRT RNG. The explicit boundary is the nine-word spatial sound call,
with a simulated return; logger entry stops the component without a return.
This does not claim real audio/native game acceptance.

The paired suite has909 cases,834 independent integer/geometry oracles,
24 fault cases,3 logger prefixes,120 actual publication cases and16 sound cases.
It covers initialization, modes, RNG seeds, signed overflow, once-only angle
corrections, live x87 control words/stack depths, aliasing geometry/scratch,
callback mutation, descriptor-base reloads, pool rejection and visibility.
Ordered observed writes, callee order/arguments, final data, faults and full x87
state agree. All909 full GPR/flags snapshots differ; this is not full processor
or byte equality. The1342-byte complete source COMDAT differs from1652 original.
No established match, assertion or comparison is removed or weakened.

The preservation audit binds fresh object and probe hashes, checks all prior
race bodies/relocations, all98 other runtime units, all495 prior matches,
previous headers and data prefixes, plus the228 semantic new data bytes.
Whole-file executable equality and original link layout remain unproven.
