# Absolute FS-relative SEH linker metadata

Owner: `crt_startup`, original entry RVA `0x69950`, complete 404-byte extent.
No production source/header, original code region, address correspondence,
compiler flag, layout assertion or function comparison changes.
Target SHA-256: `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Read-only Ghidra identity/instructions/callers are retained in
`build/seh-absolute-startup-ghidra.json/log`, with `get_program_info` first.

## Original and compiled operands

The entry reads the thread exception-chain head from FS:[0], publishes its own
registration through FS:[0], then restores the saved head through FS:[0].
Authenticated original instructions at VA `0x469950`, `0x469966` and `0x469ad8`
contain four-byte zero displacements. The existing `__except_list` correspondence
is the segment-relative value0, not an image address or memory-backed C object.
The complete pinned startup COMDAT has corresponding DIR32 relocations at
byte offsets2,25 and394. Two additional SECTION/SECREL references occur only
in CodeView debug metadata. Whole-object scanning distinguishes these explicitly;
it does not disassemble debug bytes as program instructions.

`tools/build_seh_absolute.py` authenticates the full original entry/fingerprint,
all three ordered FS access roles and the existing evidenced zero binding.
With `--manifest`, it checks current complete objects/hashes and rejects unknown
non-debug consumers, non-FS/indexed/nonzero operands, relocation/addend changes
or an incomplete access chain. The original and compiler bytes are only read as
evidence; none are copied into the generated object.

## Semantic COFF recipe

The generated 56-byte i386 COFF object contains no sections, code or initialized/
uninitialized runtime storage. One external symbol record names `__except_list`,
with value0, section number-1 (absolute), type0 and no auxiliary symbols. The
header timestamp is0; the canonical string table holds the symbol name.
The object is deterministic and validated against its exact semantic recipe.

[Microsoft's COFF section-number definition](https://learn.microsoft.com/en-us/windows/win32/debug/pe-format#section-number-values)
identifies an absolute symbol as non-relocatable and distinct from an address.
This definition is the metadata equivalent of an assembler absolute equate;
it supplies neither a fake object at NULL nor a substitute exception handler.
The pinned compiler still builds every complete production translation unit,
and the pinned linker consumes this code-free support object.

## Native linker, thread and dispatch validation

`build/seh-absolute-native/890db60764864d2dae9d0f41772de081/result.json`
records fresh pinned-compiler/linker validation with `/NODEFAULTLIB` and kernel32.
Two executables run successfully at image bases `0x400000` and `0x600000`, each
passing34 assertions. Their absolute FS operands remain0 and have no HIGHLOW
base relocations. Actual loaded bases are checked. Independent TEB self-pointer
access and the pinned SDK's NT_TIB offsets establish the real thread head.

A main-thread application registration stays active while a worker registers
its own handler, handles five real continuable exceptions and restores its head.
The main thread's head remains unchanged and its own handler then handles seven
exceptions before restoration. These are probe-only application handlers using
real OS dispatch, not implementations or stand-ins for `_except_handler3`.
No production startup/game execution is claimed.

A deliberately wrong offset4 metadata fixture is rejected by the generator's
validator and fails the native head check before any head write. Omitting the
object fails linking with the expected unresolved `__except_list`. Both negative
controls are preserved. Failed early probe compilations are retained separately;
only the successful report establishes native evidence.

## Complete production diagnostic

`tools/link_production.py` replaces ad-hoc invocation with a reproducible command.
It rejects partial source queues, failed compilations, stale inputs/compiler
locks, altered/duplicate/foreign objects and metadata substituted for code units.
All original DLL import libraries are explicit; default libraries are disabled.
Fresh support manifests bind the original import recipes and absolute operand
chain. A unique report records every input hash, actual linker arguments/errors,
unresolved symbols, code/support object counts and incomplete certification state.
Production link inputs are rechecked after LINK returns.

The metadata object is counted separately from complete code units. It resolves
one linker symbol without adding runtime bytes or changing any existing function
match. `_except_handler3`, other missing definitions, original linked placement,
complete non-code recipes, two clean identical image builds and native game checks
remain unfinished. A successful diagnostic link cannot certify executable equality.
