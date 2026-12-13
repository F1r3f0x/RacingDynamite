# Windows genuine FP linkage record

Owner crt_startup, complete production crt_startup.c. Scope RVAs69540/69560/
69570/695B0 and original data4BB090..4BB0AB. The original target remains authenticated
by decomp/target.json. Read-only program identity, original instructions and
callers are retained in build/crt-fp-linkage-next-ghidra.json. No guessed FP marker,
default CRT, copied instruction blob or production stub is introduced.

The pinned LIBC.LIB (lock hash2605dee35360600b9794f14138d44d2a89aab5d7346d7694a6dac3ecde574370)
contains one defining member for __fltused, alongside __ldused, ___fastflag,
__adjust_fdiv, __FPinit, __FPmtinit and __FPmtterm. Its complete writable28-byte
record has DWORD offsets0,4,8,C,10,14,18 and values9875,9873,0,0 plus three symbol
relocations to __fpmath, __fpclear and __fpclear. This is symbol-bearing compiler
library evidence, not an inference from a lone magic value. The member's four
complete code functions corroborate original fpmath469540, clear469560, dispatch
initializer469570 and flag exchange4695B0. Existing source initializer4BB0A0 and
FDIV cell4BB09C independently anchor the record. Every scalar, callback target,
relative offset and original writable property must agree across all28 bytes.
The compiler library member is inspection evidence only; none of its code or
object is linked into the reconstructed production build.

The source retains existing g_startupPrecisionInitializer and
 g_crtStartupFdivFeature backing. It adds only the five missing four-byte fields:
_fltused9875 at4BB090, _ldused9873 at4BB094, __fastflag0 at4BB098, and two callbacks
at4BB0A4/4BB0A8 pointing to the original clear function. These are semantic C
initializers and verified correspondences. Original final data placement remains
a separate unfinished linker-layout problem. No duplicate existing cells or
zero-marker stand-ins are substituted. The original clear body is exactly RET;
the source's empty C function recovers that real behavior, not a fabricated helper.
The flag function returns the previous full DWORD and writes its argument once.

## Independent anchors, complete comparisons and scope preservation

The archive's first linker-symbol index maps all seven public data names to the
same defining member at archive offset795346, hash
e977f970689ed98c1da7e5679771fe24a3734bd54d6b7629911ee4dc850d5e4b.
This avoids treating undecodable unrelated members as evidence or guessing a
symbol from a byte-pattern search. The existing FP initializer at4BB0A0 and FDIV
cell4BB09C independently imply base4BB090 from member offsets10h/Ch. The original
flag helper's actual read/write operand4BB098 supplies another direct anchor.
The complete original28-byte record agrees with all seven fields and three real
function relocations. The clear, initializer, dispatcher and flag helper bodies
also agree in full after independently evidenced reference resolution. This
corroborates this record; it does not prove the compiler's historical identity.

Fresh Ghidra data memory/xrefs are build/crt-fp-linkage-data-next-ghidra.json.
The complete28-byte read has no gaps. The earlier function-level requests for
clear469560 and flag helper4695B0 fail because the read-only project does not
define them. Those failures are retained and are not successful disassembly or
caller evidence. Authenticated PE/FPO extents and the symbol-bearing library
provide their complete instructions. The original clear pointer occurs in both
thread-hook fields. Empty Ghidra xref lists do not exclude computed or undefined-
code consumers. Original common math dispatch46CF15 reads fastflag4BB098;
fpmath writes FDIV4BB09C and cinit reads initializer4BB0A0.

Focused source build/matching/d9b4093035b847fe88727e27a06aaa23 matches the entire
one-byte clear and16-byte flag helper, while preserving23-byte fpmath and56-byte
floating dispatcher. No assembly or compiler-profile exception is added. The
source record is checked through complete scalar/pointer definitions and their
real relocations, including the two existing cells. Its20 new initialized bytes
extend the existing startup data; every prior byte/reference is preserved.

The new declarations renumber the generated startup scope from $T25606 to
$T25620. Its complete12-byte record is independently relocated through actual
LABEL-class definitions in the same complete404-byte entry and checked as
FFFFFFFF/469AA3/469ABE against original47AFE0 before rebinding. The entry's raw
code and both label offsets are unchanged. Its pre-existing one-byte stack-cache
difference remains different; no scope offset, exception continuation, original
range or comparison rule is weakened. Evidence is retained in
build/crt-fp-linkage-scope-rebind-next.json. Preliminary unresolved-scope results
remain in build/crt-fp-linkage-before-scope-rebind-next.json.

## Verification limits

The audit authenticates the locked library, linker index, entire member record,
four complete member code bodies, entire source-built record and scope row. It
checks every old startup function, all previous data/directive/constructor
sections and all77 other production units. Two independent emulator instances
execute complete original/source clear and flag functions for8,192 paired cases,
checking full register state, flags, stack cleanup, previous-value return and
DWORD write semantics. Inputs include full-width DWORD patterns through seeded
random cases and varied arithmetic/direction flags. This is component emulation,
not native complete startup or full-game validation.

A genuine __fltused definition must resolve the production link without copying
or linking the library member. The diagnostic remains unfinished for all real
remaining dependencies. Relocation-aware function matches, semantic data recovery
and a lower unresolved-symbol count do not establish original linked placement,
a complete executable, two reproducible image builds or exact EXE equality.

The inspected race roots20E60 and2BC20 are retained as independent evidence in
build/race-small-link-roots-next-ghidra.json. They expand into still-unreconstructed
input/effects children; no partial substitute root or new unresolved call boundary
is introduced by this FP batch.
