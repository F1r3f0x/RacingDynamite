# Input runtime declarations under C++

The two existing early declarations in decomp/src/input.c now have guarded C
linkage: `_strupr` and `strstr`. The actual SDK/default-library ABI determines
this linkage; it says nothing about historical game language. Production keeps
its C frontend, exact signatures, header paths, profiles, storage, source forms
and pinned default libraries. No runtime implementation is reconstructed.

## Original scope and declaration order

The complete input owner has18 source functions. The direct consumer is
Input_MatchCheatCode at RVA56120,55 bytes. The authenticated original calls
`_strupr` at VA456126, targeting478A40, then `strstr` at456134, targeting469CA0.
Both are ordinary caller-cleanup runtime interfaces. The first mutates the
supplied string; the second searches the existing ring. The existing success
path still clears16 DWORDs toFFFFFFFF. Neither declarations nor behavior change
except their C++ language linkage.

Identity-first, discard-only Ghidra inspection of15 real input/audio runtime
caller roots and incoming references is retained in
build/runtime-string-owner-linkage-controls/original-evidence.json. Its99
responses have SHA256
718d8d237c4c5dd7700213641d7d2d848248a0ecbf6d7e3d1ceca55e7847fa65.
Every memory response agrees with authenticated IGN_WIN.EXE SHA256
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
An independent PE operand audit checks all26 runtime calls across those roots;
only the two input declarations need changing.

Input declares the APIs before including its DirectInput Windows view. The
pinned WINNT.H line4468 includes string.h, whose declarations have C linkage.
Without guards, natural complete-input C++ compilation reports two C2732
conflicts at SDK STRING.H lines161 and163. Guarding the existing declarations
removes both conflicts. Audio already includes its Windows SDK through audio.h
before its runtime declarations; its24 runtime operands retain the same six
canonical C identities with and without a guard. Audio source is unchanged.

## Controlled complete units and ABI fixtures

Eight complete-owner C/C++ compiles cover unchanged and guarded input/audio.
The independent audit repeats170 complete C comparisons and records152 explicit
unresolved C++ game identities, plus the one expected unguarded input compile
failure. All85 C functions across the two owners retain their exact raw
instruction/reference tuples, frame records, public identities and full
numeric/storage contributions in both source controls. Input retains15 matches
and3 differences; audio retains65 matches and2 differences.

The natural guarded input C++ object compiles all18 functions and refers to
canonical `__strupr` and `_strstr`. Its game identities remain decorated and
unmapped. There is no guessed alias, C++ frontend adoption, ABI change or new
source match. Compiler-provided routines remain external provenance. The
canonical-path validation compiles the actual updated production input file
under C++ separately from the production C build.

Eight code-free ABI controls test both SDK include orders and both frontends,
with and without the guard. Seven successful objects each contain exactly two
canonical runtime function-pointer references and zero game instruction bytes.
The unguarded, declaration-first C++ fixture reproduces the two expected C2732
errors; SDK-first succeeds. No fixture is linked into production. A first
operand-audit driver attempt looked up an unrelated stdcall callback using its
C spelling; its failed receipt is retained, and the corrected audit restricts
that census to the15 declared runtime caller roots.

The selected production source is exactly the qualified C control. All prior
layout assertions, source bodies, shared data, addresses, compiler/library
identities and the25-case calibration bound remain mandatory. Canonical full
builds, current comparison records, actual-index gates, full tests, audits,
exports and production linking must bind this change. Source/executable equality
against the parent is reviewed separately from equality with the original.
Native whole-game acceptance and literal original executable equality remain
unfinished.
