# Native vector dot-product operand order

Authenticated Windows target SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline08633f5:363 relocation-aware matches,451 different,2 blockers among816
reconstructed functions. Owner: math3d, complete production unit. Edited RVA65960;
expanded preflight includes compiler-affected64b80,64c00 and655f0. No header,
original range, address correspondence, compiler flag or data definition changes.
All old assertions remain and the dot adds24-byte vector and0/8/16 member checks.

## Authenticated instructions and compiler limitation

All five fresh read-only Ghidra program identity, complete disassembly, metadata,
decompilation and xref requests succeed in build/vector-dot-operands-next-ghidra.json.
The complete original29-byte region loads argument b from ESP+8 into ECX, then
a from ESP+4 into EAX. Its six QWORD reads are b.y,a.y,b.z,a.z,b.x,a.x. Each pair
is multiplied in that order; two popping additions form (Yproduct+Zproduct)+Xproduct.
The extended accumulator stays in ST(0) through RET. Eight recorded callers occur
in lighting and normalized-difference code. Every declared original extent and
inventoried caller is independently decoded in each audited build.

The committed C expression already associates Y/Z before X, but the pinned
compiler reverses the first two multiply operand selections and argument loads.
Historical expression/temporary/volatile-read probes are recorded in
windows_memory_vector_matching.md and windows_small_foundation_matching.md.
A fresh complete-unit volatile-vector-view probe still has29 bytes and eight
actual differences; it is discarded. No usually-commutative floating-point
assumption turns that result into an instruction match.

The documented hardware exception uses inline x87 instructions for exactly the
native argument/read/product/add order. It uses only caller-clobbered EAX/ECX and
the x87 stack; the compiler supplies RET. The existing C double interface returns
the native extended ST(0), without introducing a binary64 spill. Named Vec3d
layout assertions bind the observed offsets. No naked byte payload, emitted
opcode, padding, C dummy locals or comparison exception is used.

The new complete29-byte COMDAT has no relocations and agrees with original hash
64d49f50826ed3219aa51ee2b1d8bc13189212bc3830319420c7ae928b4aefb6.
Focused build ab2e5d71fc444bc39df683b05d476a70 records12 math matches and six
differences, preserving all11 prior math matches. The prior C fault-order witness
is concrete: when both vectors are inaccessible, it faults on a+8; original and
new code fault on b+8. That difference is corrected rather than disregarded.

## Unedited compiler effects and unchanged state

QuantizeRGBToPalette64b80 changes124 to123 source bytes; ModulateTextureLightmap
64c00 remains976 bytes with instruction scheduling/operand changes. Both source
bodies are unchanged and remain different; no new native lighting claim covers
them. Reviewed instruction diffs are retained as vector-dot-lighting-code-diff.txt.
ApplyLight655f0 retains all807 code bytes, but six references to four private
numeric symbols rename T605..T608 to T609..T612. Actual storage-class3 symbols
remain at data-section offsets4,8,16,24 with identical complete section bytes,
flags and relocations. The audit verifies these source-object data identities;
it neither assigns original addresses nor changes function comparison rules.

All15 other math runtime definitions are unchanged apart from those numeric names,
as are all runtime data/directives/COMMON extents. All77 other production units
must retain identical runtime material. No symbol correspondence, global backing
or source ownership is changed by this assembly exception.

## Current component and native evidence

Current complete-unit build5205ae1106484b51ab81498e0bebec04 supplies math3d and
a freshly built complete ftol unit for the native probe. The component test
executes the entire original and compiled dot for12288 paired cases:1024 finite
integer-vector sets,1024 exceptional-bit-pattern sets (including quiet/signaling
NaNs, infinities, signed zero and subnormals),512 of the latter with identical or
partially overlapping/unaligned vector addresses, each under six masked x87
control words37F,27F,07F,77F,B7F,F7F. It compares all general registers/flags,
eight physical FPU registers, status/control/tags, stack cleanup, source memory
and the exact ordered six-read trace. An independent exact integer oracle checks
bounded finite nonzero results. Four paired memory faults agree in instruction,
state and preceding reads, including crossed pages. This does not qualify the
emulator's unmasked hardware exception delivery.

The native Wine probe links both complete production objects with pinned LINK,
/NODEFAULTLIB and actual kernel32, with no external service models or copied
original instructions. It checks1536 native cases (256 bounded nonzero integer
vector sets across six control words) against independently encoded exact80-bit
integer results, unchanged control words and clear exception flags. Its test-only
fltused data marker is9875 with no runtime references; production's genuine
linkage record is not substituted. Receipt:
build/vector-dot-native/ebcec48d28bf486e99f49e7f2f4c34c8/result.json.
No native lighting, NaN-payload/unmasked-trap or whole-game certification is claimed.
Full/index audits bind identical current-batch tested runtime material and receipts.

Full completion, required tests/fidelity/DB audit/export checks and the normal
actual-index gate must preserve all363 prior matches and export only the genuine
dot match to SQLite and both dashboards. The other differing math functions,
two code-region blockers,27 missing production-link symbols, original layout
and exact executable equality remain unfinished.
