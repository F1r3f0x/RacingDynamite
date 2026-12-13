# Native x87 environment and abstract flags

Authenticated IGN_WIN.EXE SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Baseline0eff298:267 relocation-aware matches,418 different,1 blocked among686
reconstructed functions and1084 candidates. New crt_float_env owner; complete
production decomp/src/crt_float_env.c and typed crt_float_env.h, no extracted code.
Affected RVAs712d0/22 bytes,712f0/23,71310/65,71360/24,713b0/161,71460/141,
714f0/60: _statusfp, _clearfp, _control87, _controlfp, _abstract_cw, _hw_cw,
_abstract_sw respectively. Original extents/fingerprints remain unchanged.

Fresh read-only Ghidra get_program_info precedes all fourteen successful
disassembly/xref requests in build/crt-float-env-ghidra.json. Complete independent
original decoding and six inventoried direct caller contexts are retained in
-original.txt and -callers.json. Public cdecl signatures agree with pinned FLOAT.H;
private16-bit/32-bit conversion contracts follow actual word loads and AX/EAX
returns. Names are semantic SDK-compatible identities, not original debug symbols.

Documented assembly exception: standard C cannot read/clear the x87 status word
or read/write the x87 control word. Only those actual hardware operations use
VC4.2 inline assembly, with ordinary typed C locals and compiler prologues/epilogues.
There is no naked whole-function transcription, copied opcode data, padding,
inline private-register contract, comparator mask or new compiler flag. _statusfp
uses waiting FSTSW; _clearfp uses nonwaiting FNSTSW then FNCLEX, returning the
captured status mapping. _control87 uses waiting FSTCW and unconditional FLDCW.
Native word-local slots and ignored upper argument halves are tested by complete
object comparison, never forced with fake padding or out-of-bounds C accesses.

All bit conversion and masking is ordinary C. Six hardware exception bits map
to the CRT abstract invalid/divide/overflow/underflow/inexact/denormal flags.
Rounding and precision selectors, reserved precision encodings and the old
infinity-control bit follow the actual switch branches. _control87 returns
(old_flags & ~mask) | (value & mask), including requested abstract bits with no
hardware representation, while loading the separate converted16-bit control word.
It does not simply return the hardware round trip. _controlfp removes denormal
from its mask before delegation. No SSE/MXCSR state, modern sanitization,
invented globals or error paths. Wrapper dependencies all target the source-built
converters at their same authenticated original VAs. Object matching does not
establish final executable equality, production linking or full layout recovery.

Complete production comparison1ff3f0b32bda463c9f7e6cd0fa776c93 matches six routines,
431 bytes total: _statusfp22, _clearfp23, _controlfp24, _abstract_cw161, _hw_cw141
and _abstract_sw60. The three pure C converters are unrelocated raw byte matches.
Public wrapper matches resolve only their actual source-built callee addresses;
they do not imply that the callee _control87 also matches. Its65-byte candidate
has12 operand differences starting at1bh: native builds ~mask in ESI, ANDs the old
EAX result, then loads new value into EAX; the candidate preserves old flags in
ESI and uses EAX/ECX for the masking. The original combined expression gives63
bytes; splitting the two mask operations gives the full65-byte extent. Eleven
local/expression/definition-order probes give63/65/67 bytes and are discarded,
preserving the six matches and clear65-byte C implementation. Reports are retained
in build/crt-float-env-control-probes.json, -control-call-probes.json and
-control-placement-probes.json. No register-forcing assembly is substituted.

The original explicit __controlfp binding in matching.json is removed only after
checking that its old VA471360 equals the actual source definition. The first
compile correctly refused the duplicate correspondence; it produced no comparison
report. Existing callers continue to resolve to that same original address.

Fresh pinned-compiler Wine integration links the complete production object from
the comparison above with a kernel32-only driver, no default CRT, behavioral
stubs or original instruction bytes. build/crt-float-env-native/result.json records
65536 exhaustive hardware words for each decode (131072 calls), all2048 abstract
flag combinations plus4096 full32-bit random encodes (6144 calls), and8192 actual
_control87/_controlfp updates. Independent bit-permutation/selector formulas check
all results, including reserved precision encodings, unknown returned abstract
bits and denormal-mask exclusion. Actual x87 control readback checks defined bits.
Six real x87 scenarios generate invalid, divide-zero, inexact, denormal, overflow
and underflow status; status reads preserve the word, clear returns the captured
mapping and removes exception flags while preserving stack TOP/condition bits.
These checks pass for the differing _control87 as well; they do not replace byte
comparison or certify pending unmasked exception delivery. Complete/staged gates
must independently protect all267 HEAD matches and refresh tracking honestly.

A later flag-composition probe for `_control87` at RVA71310 is retained in
`build/crt-control-composition-next-ghidra.json` (fresh authenticated identity,
complete instructions and callers) and
`build/crt-control-composition-trials-next.json`. Six equivalent C formulations
emit 61, 63 or 65 bytes without reproducing the original register order. None is retained. The existing65-byte C/hardware implementation remains
different; no hardware instruction, local-word layout or comparison rule changes.
