# Texture-loader logging arguments

This corrects an existing C reconstruction to the authenticated Windows caller
ABI. The complete texture loader at RVA 0x19D10..0x1AC33 (exclusive) remains
`different`: 3919 rebuilt bytes versus 3875 original. No function match or C/C++
matching-byte credit is added. The owner remains `decomp/src/race.c`; compiler,
frontend, headers, layouts, buffers, literals, data and runtime policy do not change.

## Original calls and the previous incorrect claim

The original loader SHA256 is
`6dbf6572a5978f28702c51264d59d7e2a1594e032eeff59b6a8faf577466d8e8`.
Its 1156-byte caller has SHA256
`317e8474f65af14343ffea2e34d6fbd86cfb2d84a544237491c768aa7d61922d`;
the call at VA 0x41918E passes no arguments and ignores the return value.
The 206-byte variadic logger at RVA 0x5B5C0 has SHA256
`9ba145a520d92bf8a4d193cde2a2f75fc5c03cf6d3b13f77cd6b357e03aaf661`.
All are independently authenticated against original image SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.

All sixteen native open-failure logging calls push the actual path used by the
preceding `_open`, then the format at VA 0x498A74, and release eight argument
bytes. The literal is `Error while trying to read %s` followed by a newline.
All opens retain flag 0x8000. The original path is at balanced ESP+0x10. This
identifies the argument object, not a native buffer capacity.

The prior source's sizing macro passes only the format in its eight expansions;
the eight read-phase failures already pass both arguments. The old comment and
older documentation incorrectly called the missing filename an original bug.
The actual original bytes refute that claim. Canonical platform/log headers
already declare `int32_t Log_Printf(const char *, ...)`; no shared prototype fix
is needed. When enabled, the real logger obtains a variadic argument-list pointer
and forwards it to a formatter over its existing 200-byte local buffer. Its
disabled path returns before formatting.

A fresh identity-first, discard-only Ghidra session retains 34 responses at
`build/race-texture-varargs-proposal/evidence/ghidra-original.json`, SHA256
`42d54f40e59c42495463ab8c2bbd3096c6333708c9438d929dc1649d76c2996f`.
The target/caller/logger/literal and every returned instruction byte agree with
the authenticated PE. The evidence map SHA256 is
`f8d6befa648fea999d09d030a5ce3f527f1cbf10159aad117f733d3f84087378`.
Ghidra's smaller inferred target/caller bodies do not trim the full FPO extents.

The two old documented original-evidence paths and the historical 291-case
receipt/model were not found at inspected locations. The earlier report also
excluded formatter effects. Those historical modeled observations are not
current ABI, formatter or native-game proof; no missing evidence is recreated
from its prose or promoted to validation.

## Selected C change and actual compilation

Only the existing sizing call gains `path`, and its incorrect comment is
corrected. Existing `path[52]` and `name[52]` source declarations remain; no native
capacity is inferred. Both loading passes, CARS' extra sizing separator, repeated
file-length queries, wrapped DWORD arithmetic, ignored read/close results,
unchecked concatenation/allocation and exit(1) paths remain unchanged.

Selected complete source SHA256:
`749ab1a02dd1c90380d2ea484c3663b3f447c4d47547e0c23b55d4cba7c5c698`.
Its actual terminal is
`build/reconstruction-experiments/run-17208b175e934be98ac1fb014b3b0620/terminal.json`.
The fresh unchanged current-path control is run-73f83696d0d446629832ad0b7f10571c.
Actual selected COFF has sixteen logger calls, each passing the same actual path
as its preceding open, the same pooled format and cleanup8. Its path home is
balanced ESP+0x14. All 93 external call names/order and 102 noncall symbol/type/
addend reference roles/order remain consistent with that control.

All 101 sibling code/reference tuples, 75 owner matches, publics, non-code
storage and sibling frames remain protected. Only the target raw FPO length
changes 3879 to 3919; locals36, arguments0 and flags0x140E are unchanged. Native
locals33 reserve0x84 bytes; selected C reserves0x90. The first actual mismatch
remains +2. Other target register/local homes and string-copy scratch registers
recolor; this is not raw outside-window equality, a complete trace certificate
or proof of fault/flags/arbitrary-alias equivalence.

Independent selection review is
`build/race-texture-varargs-type-proposal/review/independent-review.json`, SHA256
`0cb25c85307d802f82319456debfb526e91fb10f5a5450e00a6cc79e83666411`.
The actual argument/reference audit is `h1-argument-and-reference-audit.json`
under that proposal directory, SHA256
`f93b7425c822deccd7dd4f289cbe6e203dbb8e368d11092f6ac64d8fac7e7f6d`.

## Bounded exclusions

H2 removes three existing automatic volatile qualifiers. Direct native/H1
operands justify testing their real register lifetimes independently of the
12-byte frame gap. It recovers the33-local frame but regresses three observed
global order pairs: end publication before pool read; accounting write before
the base snapshot read; Cars offset read before the postfatal base reload.
It is rejected, including for any partial-fidelity adoption.

H3 uses five equivalent explicit volatile-cell views, retaining the existing
accounting macro. The globals are already volatile; this is a compiler lvalue
lowering/control hypothesis, not repair of a missing global qualifier. It still
fails the same three required event pairs and is rejected. No buffer, padding,
barrier, shared type, flag or source-order permutation is introduced.

Four actual compiler invocations cover the control and three hypotheses. One
additional wrapper attempt failed official JSON schema validation before any
compiler/ledger start. Its original metadata/log remain immutable; a separate
runner form retains every falsifier under the allowed context field. It is
conservatively charged as an attempt, not counted as a compiled source result.
Source trees are reachable under
`refs/reconstruction-candidates/20261128-race-texture-varargs/`.
The final review with corrected first-mismatch detail is
`final-review-with-h3-first-mismatch-correction.json`, SHA256
`3268e9c589a0b676de929101ecce9f57aeb97a52aca6c2c7cfc9712ff71e61f4`,
under `build/race-texture-varargs-type-proposal/`.

## Qualification and limits

The coherent source-only adoption batch is recorded under
`build/race-texture-varargs-adoption/`. This is batch three since the preceding
full suite, so the full unittest suite is required, together with complete queue
preservation, fresh25-case calibration, fidelity/database audits, current exports,
production linking and the normal fresh actual-index hook. Actual hook-context
primary artifacts must be retained and compared with canonical code/reference/
frame/storage signatures. The final receipt binds actual results.

The original3875-byte comparison remains strict. Source language confidence is
unknown; choosing C does not recover historical source boundaries. No new match,
matching byte, executable equality, complete filesystem/formatter behavior,
native game acceptance or two clean target-identical release builds is claimed.
