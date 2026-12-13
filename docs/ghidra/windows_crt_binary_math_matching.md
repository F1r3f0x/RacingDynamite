# Windows CRT binary64 sign and rounding leaves

Authenticated original SHA256:
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.

This batch owns RVA75BD0 (__frnd,21 bytes) and RVA75BF0 (__copysign,40 bytes)
in the complete direct crt_binary_math unit. Original filenames and translation
unit boundaries are unknown. No existing production unit is split. Preflight
covers both complete extents, source/header, ownership policy and this evidence.
The baseline is a992675:364 relocation-aware matches,452 different,2 blocked,
818 reconstructed functions in80 complete units. Both new entries were named,
unreviewed candidates; neither was an established match or link replacement.

## Original instructions and callers

Read-only Ghidra inspection begins with get_program_info and authenticates the
Windows image. Eighteen successful requests inspect both leaves, complete
instructions/xrefs, and both caller bodies without truncated output. Evidence is
build/crt-fp-leaves-next-ghidra.json and
build/crt-binary-math-callers-next-ghidra.json. Raw complete original bodies and
inventoried direct-call contexts are independently decoded from the authenticated
PE into crt-binary-math-original-callers.json in each audited batch build.

The integer-type classifier __d_inttype at73780 calls the rounding leaf at
4737A9 and4737D4, pushing one binary64 operand each time and comparing the x87
return against that operand. The second call uses a spilled half-scaled value.
The ldexp body at76640 calls sign transfer at476776 with two binary64 operands
and consumes ST0. These observations establish the stack arguments and return
convention; inherited Ghidra labels are not used as ABI proof.

Sign transfer copies the magnitude operand's low DWORD unchanged. Its high DWORD
is ((sign.high ^ number.high) & 7FFFFFFFh) ^ sign.high. The final FLD is observable:
a signaling NaN becomes quiet and sets invalid; a subnormal sets denormal-operand.
The result preserves the magnitude payload and takes the supplied sign bit,
including signed zero and NaN signs. The source uses a named binary64 union and
word-pair type, with assertions for double/word/union sizes and high-word offset.
The named word-pair assertion replaces an initially attempted nested offsetof
expression unsupported by VC++4.2; no layout constraint is dropped.

The rounding leaf loads its binary64 argument, executes FRNDINT using the caller's
current x87 rounding mode, spills to binary64 and reloads the result. The caller's
control word is never changed. The spill/reload, precision/invalid/denormal flags,
signed zero and NaN behavior are part of this routine. An integer conversion or
floor-like approximation would change those semantics. The documented assembly
exception expresses only the hardware load/round/store operations; C allocates
the local result, returns it in ST0 and emits the stack cleanup. No instruction
byte literal, copied original body, naked-function template or per-function
optimization override is used. Sign transfer is entirely C.

## Complete matches and native validation

Pinned VC++4.2 builds the complete unit under the existing matching flags.
Focused build/matching/e707157df8614c86814b9e0e33e6300f records both full COMDAT
matches, with no code relocations, padding, region trimming or new global binding:

| RVA | Complete bytes | Original and source code SHA256 |
| --- | --- | --- |
| 75BD0 |21|c11115795b18f3bf53aea4f15d1bf9c2bbaca471d56c9ec05344206735be94cc|
| 75BF0 |40|739292ee8422e8092a5a0ee40fa5f10ac5485d4c38318582c240ef43f032800f|

The full focused object SHA256 is
59811c4c944befbd09ee1543694a77202bfb8fca789d4428ff5bebcaca1149bb.
The batch audit compares all existing complete units, runtime sections, functions,
references, COMMON and directives against the committed baseline. The only new
unit has two functions and no initialized runtime data, global storage or callees.
Its ordinary default-library directives do not change the /NODEFAULTLIB link.

Native receipt build/crt-binary-math-native/1967d2ae6691415caec7921877ac9eb1/result.json
binds the actual production object, probe source, executable and output. The pinned
compiler/linker build the whole production unit into a Kernel32-only driver with
/NODEFAULTLIB. No original instruction bytes, modeled service or substitute math
implementation are linked. A test-only unreferenced fltused datum supplies fixture
linkage metadata; the real production FP record remains startup-owned.

An independent Python integer/Fraction oracle checks6144 native calls,3072 per
function:256 inputs under twelve precision/rounding controls. Inputs include both
signs of zero, subnormals, normal limits, ties, large integral values, infinities,
quiet/signaling NaN payloads and seeded full-width random bit patterns. The oracle
constructs expected80-bit extended encodings directly and checks the entire result,
all six sticky exception flags, unchanged control word, stack TOP and result tag.
Rounding uses integer quotient/remainder, including nearest-even and directed modes;
it does not use the candidate function or host rounding as its decision oracle.
Undefined/rounding condition indicators C0/C1/C2/C3 are not asserted by this oracle.
Exceptions are masked; native unmasked traps, the complete CRT dispatch/math graph,
game startup and original executable layout remain outside this bounded test.

Full workflow completion and the actual-index gate protect every previous match
and export SQLite to both dashboards. Two complete function matches add61 matched
code bytes; they do not resolve the25 outstanding production-link symbols. The
CIasin/CIfmod dispatch roots and their actual dependencies remain unreconstructed.
These leaf matches do not establish a complete production link or exact executable
equality, and no final certification is claimed.
