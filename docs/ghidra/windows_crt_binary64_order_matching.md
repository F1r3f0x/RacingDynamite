# Binary64 expansion register and access order

Owner crt_float_output, complete production decomp/src/crt_float_output.c.
Declared scope: Crt_Binary64ToExtended80 RVA71D30/188 and the unchanged C decimal
builder747D0/923, whose generated code changes with compiler context. The matched
_fltout71CC0/103 caller is protected. Authenticated Windows image SHA256 is
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
Original filenames/TU boundaries remain unknown; no headers, assertions, original
ranges, correspondences, compiler flags or comparison rules change.

Identity-first readonly Ghidra artifacts are build/crt-binary64-order-ghidra.json
and build/crt-binary64-builder-ghidra.json. Independent complete188/923-byte
instructions and complete103-byte caller contexts are retained in
build/crt-binary64-order-original.json: calls471CCD and471CED respectively.

The previous184-byte C converter has different partial-register allocation,
prologue, promotion/branch form, zero stores, shifts and normalization schedule.
Native code reads top WORD through DX before saving ESI, keeps exponent in SI,
sign in DX and low/high significands in EBP/ECX, and restores EBP before zero/final
WORD writes. Native normalization reloads both stored DWORDs, masks the carry,
and tests the new high word between the low/high stores. These differences affect
complete instruction equality and fault register/partial-write state.

Two complete-TU C trial sets retain32 candidates each. Switch/branch, zero-value,
mask/OR, declaration-order, promoted-exponent and chained-store forms all remain
different (176..189 bytes); eight also alter the unsolved decimal builder. Exact
sources, commands, objects and comparisons are in build/crt-binary64-order-candidates
and build/crt-binary64-refine-candidates. No C trial is installed.

The selected symbolic assembly exception matches the entire188-byte isolated
COMDAT without references, padding, byte directives or copied instruction blobs.
It retains the original existing local types without runtime initializers. Input
WORD/high-DWORD/low-DWORD reads finish before any output writes, both signs of
zero become positive zero, finite subnormals normalize with native reloads,
normal exponents gain3C00, and special exponents become7FFF while shifted payloads
remain. Exactly ten bytes are written; the following WORD stays untouched.
No x87 conversion, NULL/range/NaN guard, sign repair or helper replacement is added.

The actual103-byte _fltout tuple and all unit data remain unchanged. The decimal
builder's C statements are byte-for-byte unchanged, but generated code changes
from726 to730 bytes under this observed VC4.2 context. It still differs from the
complete923-byte original; no match or improvement claim is made for it. Both
extents remain full and strict. Fresh native testing executes the changed builder
as part of the actual output dependency closure, rather than reusing its old
behavioral receipt.

Fresh /tmp/probe-crt-binary64-order.py compares all188 original/source bytes in
1924 paired states with no external model or original-code fallback:1872 returns
and52 faults. All ordered accesses, faults, GPR/EIP/EFLAGS, x87, stack and data
agree. Independent arbitrary-width significand/exponent arithmetic checks every
normal result and all untouched surrounding bytes, including640 overlapping
input/output cases and unaligned pointers. Faults cover top/high/low input words,
staged output fields, post-initial-store normalization reloads, arguments and the
call stack. Prior C has1916 binary-state differences,44 at faults, but no normal
output-byte differences; these are not claims of1916 numerical bugs. Four complete
immutable strings authenticate26 initialized bytes, and the two actual COMMON
records authenticate42 original loader-zero bytes/virtual bounds.

Fresh /tmp/native-crt-binary64-order.py rebuilds its observer with pinned CL/LINK
and links four complete current production objects: output, binary conversion,
extended arithmetic and extended scaling. A new unique directory retains every
source/vector/object/log/executable/result; earlier artifacts are preserved.
The actual KERNEL32-only /NODEFAULTLIB executable passes6192 cases and600057
checks:1836 binary64 patterns (also six overlap offsets),2520 raw extended
format/precision/flag cases, and1836 real _fltout calls. Independent integer models
and mathematically regenerated power factors are rerun, with no original code,
substitute CRT helper/global or fabricated _fltused marker. The native image's
unique complete188-byte converter equals its actual source COFF body inside an
executable section. Manifest, all four object hashes, observer/oracle/vector/
result hashes and executable identity bind the fresh run. This executes the real
conversion/output pipeline under Wine; it is not original-binary differential
execution, full original instruction equality of the decimal builder, native
fault-register certification or whole-game acceptance.

Full and actual-index gates must preserve all544 prior matches and add only71D30:
545 relocation-aware matches/483 differences/one blocker among1029 reconstructed.
The decimal builder, missing game definitions, original production layout and
byte-for-byte executable equality remain unfinished.
