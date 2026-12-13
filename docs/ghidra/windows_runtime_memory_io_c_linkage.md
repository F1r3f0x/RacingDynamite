# Retained memory/IO declarations under C++

Only the existing memmove and _commit declarations gain guarded C linkage in
crt_memory_move.h and crt_stdio.h. Signatures, includes, other declarations,
assertions, data, game frontends and locked default libraries remain unchanged.
Runtime implementations stay external provenance and earn no source match credit.

## Original ownership and ABI

The runtime provider inventory binds memmove to RVA71DF0/334, SHA256
ac63fa3741c352ad4fa87af178a275da5b1ef89496e2e066c8616b87ba211afe,
and _commit to RVA6FAE0/111, SHA256
15598fb8327b075aadd8758fa2769249c69de05b174a32520931ea8578f3345c.
The corresponding canonical COFF identities are _memmove and __commit. Pinned
STRING.H and IO.H declare these signatures inside C linkage. No address alias,
new runtime implementation or library replacement is introduced.

Identity-first, discard-only Ghidra responses in
build/runtime-memory-io-linkage/original.json have SHA256
718c7ccfd5cf0dbdb76d57ecfb66d2daa29f2467c87dc41b0128d126b4bbf298.
All five memory windows were independently checked against authenticated target
7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782.
The full provider bodies and three captured callers show three stack arguments
and caller cleanup for memmove, one stack argument and caller cleanup for _commit.
The recorded xref pages have no further pages; this is not an exhaustive search
for indirect or undiscovered callers. See evidence-review.md beside the receipt.
Original memmove's backward path clears DF after STD; its forward REP paths do
not first clear incoming DF. The linkage guard changes none of that behavior.

Scope is the two retained headers, the existing code-free windows_runtime_abi.c
consumer, and complete race_vehicle_effects owner RVA2BC80/9816 as an experimental
consumer. Corrected preflight-qualified.log declares the canonical owner and files;
the initial preflight omitted its source and failed, retained as preflight.log.
There is no runtime source ownership or game implementation change.

## Pinned compiler controls

The original eight VC4.2 invocations, commands, exact header/source copies, logs
and object hashes are retained in build/runtime-memory-io-linkage/abi-controls.json.
Six data-only probes consumed adjacent header snapshots through quoted includes;
they are copied-header controls, not canonical-path controls. The two complete
mandatory ABI units use the actual production header paths:

| Context | Actual result |
| --- | --- |
| Copied old project declarations before SDK, C++ | C2732 for memmove and _commit |
| Copied old project headers only, C++ | C2732 for memmove through transitive SDK include |
| Copied guarded project headers only, C++ | Two canonical DIR32 references, no code |
| Copied guarded project declarations before SDK, C++ | Same two references, no code |
| SDK before copied guarded project declarations, C++ | Same two references, no code |
| Copied guarded project declarations before SDK, C | Same two references, no code |
| Complete mandatory runtime assertions, C | Compiles, no code/references |
| Complete mandatory runtime assertions, C++ | Compiles, no code/references |

Four further controls in build/runtime-memory-io-linkage/canonical-abi use
explicit relative paths to the actual production headers; snapshot filenames
cannot shadow those includes. Canonical old declarations-first reproduces both
C2732 errors. Canonical guarded C++ declarations-first, C++ SDK-first and C
all compile with exactly _memmove and __commit DIR32 references and no code.
The original receipts are unchanged. ABI-path-context-review.json records the
include-shadowing finding and the bounded four-invocation context correction;
all twelve actual invocations remain visible rather than resetting their count.

These separate code-free experimental address tables never enter production or
shape its code. All assertions remain. Old and selected canonical controls use
the same production header paths. An independent review checked signatures and
include order; the complete-owner control below independently qualifies that
production path. No comparison rule or preserved implementation is weakened.

## Complete-owner experiment and preservation requirements

Two earlier C++ vehicle runs compiled the owner but failed the mandatory ABI unit;
no build manifest or function comparison was produced. Their owner objects and
failure logs remain hash-bound in failed-CPP-artifacts.json, not relabeled success.
The same frozen frontend hypothesis was retried with both changed header paths
explicitly declared against the committed baseline. CPP-runtime-unblock.json
records the new prerequisite evidence without resetting the trial budget.

The complete C++ assembly-reference control run-ad6a57f599fb4622b9c8b9f2f3ee2016
retains the full9816-byte match, all storage/publics/frames and no preservation
loss. The complete ordinary C++ candidate run-d96e2b857d0441a897d68751c161abae
emits10363 bytes and a differing frame, so it is rejected. Both source and global
frontend profile are restored. This resolves two concrete C++ ABI compilation
errors, not production comparison blockers or high-level recovery of this root.
Historical game language remains unknown. See the vehicle effects record.

Final acceptance requires fresh full67-owner preservation, the25-case calibration,
full unittest suite, audits/exports, production link and normal actual-index hook.
All878 tests passed before the fixture-context prose correction with identical
production, policy, tooling and test inputs; test-scope-qualification.json binds
that exact scope. Fresh matching/calibration/link/index checks bind the corrected
evidence text. No production or test change follows the successful test run.
Actual proof locations and terminal results are recorded in
build/runtime-memory-io-linkage/review.json and final-proof.json after validation.
Every established match/source form, backing and layout assertion remains protected.
No literal executable equality, native game acceptance or clean release
reproducibility is established by these declarations.
