# Bounded matching research, 29 November 2026

The production baseline is `af97683b21b0e917babc03c7b60acfa88d27592c`,
snapshot `c81c86ac8ede194f8ae23c14a2e4470f9030d99c1c3e526e22fed40dcb7a042c`.
It has 733 relocation-aware matches, 70 differences and zero production blockers
among 803 source functions. Matched forms are 352 assembly-free C/C++, 22 hybrid
and 359 assembly bodies, covering respectively 33,853, 2,561 and 232,690 bytes;
the matched range union is 269,104 bytes. These source forms do not establish
historical source language. Vendor identities receive no source-recovery credit.

This investigation adopted no implementation, profile, mapping or ABI change and
claims no new function match. All candidates remain separate reachable Git trees.
Original instructions and callers were read through serialized identity-first
Ghidra sessions and independently checked against the authenticated image SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
The unchanged controls use complete canonical production owners and the locked
VC4.2 compiler. Failed candidates do not establish original assembly.

## Scope and measured outcomes

| Owner / RVA | Native / baseline bytes | Investigated mechanism | Measured result |
| --- | ---: | --- | --- |
| race / `0x3E710` | 673 / 680 | Short-circuit X/Z zero tests, then direct listener branches | Grouped-word and ordinary-double conditions both emit integer sign-mask tests, remove the sole EBX save and produce 689 bytes. Direct C branches recover the native 6-local-word, 9-argument-word, flags15 frame and produce 669 bytes. The whole body remains different. |
| lisa / `0x51470` | 629 / 623 | Direct global record views; signed scalar capture; local global-optimizer setting | Both source variants remain 623 bytes without the native one-word frame. Global optimization off becomes 1,035 bytes without an FPO record. The explicit optimization-on control reproduces the baseline. |
| race / `0x1F410` | 1,233 / 1,233 | Volatile table reads; volatile existing descriptor; address association | Table qualification produces 1,223 bytes; descriptor qualification produces 1,221 and moves a pixel store before the handle read. Reassociating nine unsigned addresses reproduces the baseline code/reference tuple exactly, including its 1,038 normalized byte differences. |
| race / `0x18DD0` | 1,156 / 1,174 | File/size declaration order; accounting expression; returned-picture lifetime; CPU and size policies | Declaration order does not recover the native registers. Three G5 accounting forms remain different. Capturing the returned picture buffer removes the extra five-byte global reload, producing 1,169 bytes while preserving every sibling tuple and frame. CPU/size controls below also fail qualification. |

The spatial candidates change later owner code, including the protected
`Race_UpdateSceneryParticles` extent from 496 to 500 bytes. The formatter's unchanged instruction
body also references a newly numbered private constant without its established
correspondence. Neither failure is suppressed. Both zero-test expressions lower
to integer tests; the ordinary double comparison introduces no x87 comparison.
The native first-listener shared store tail, scaled-address computation and
request-argument schedule remain unresolved.

LISA direct-record views also change an already-different polygon emitter from
1,706 to 1,712 bytes. The signed-capture trial preserves every sibling tuple,
backing contribution, public and frame. Both complete matched row regions
(`0x537DC+1111`, `0x53CC8+2174`) remain covered by preservation checks. One initial
candidate had a mechanical `edge`/`short_edge` replacement error; its failed
compile is retained and counted, and the corrected trial uses the same hypothesis
budget. No frame slot or larger object is invented to explain the native frame.

The HUD table/descriptor trials preserve all sibling code, backing, publics and
frames. The opaque 64-byte graphics-dispatch argument view does not establish
that this caller's authenticated 32-byte stack descriptor is larger. Its two
uninitialized words remain untouched.

## Track-loader compiler-context reassessment

The loader's native zero-extra COL/POS accounting uses memory ADD; aligned
PAN/SHD/TAB accounting uses load/LEA/store. Ordinary assignment, corresponding
unsigned-word compound assignment and direct compound assignment with unsigned
RHS under G5 produce 1,174, 1,176 and 1,174 bytes, retaining load/add/store.
The earlier [CPU qualification](windows_race_cpu_matching.md) already records
G5 RMW expansion. It should be checked before repeating source-syntax variants.

A fresh unchanged G5 control reproduces all 75 owner matches and 27 differences.
G3 canonical and compound cases become 1,135 bytes; adding the independently
controlled picture snapshot becomes 1,130. Each G3 case retains only 58 owner
matches, adds no match and removes the native pairing NOPs. Historical complete
G4/default controls in `build/race-loader-literal-order` likewise emit 1,135 bytes
without these NOPs; they are historical observations, not fresh qualification.
No global CPU profile is adopted.

The unchanged G5 explicit favor-speed pragma control reproduces the complete
baseline owner. Target-only favor-size variants become 1,115 bytes, or 1,110 with
the picture snapshot, lose the native FPO form and change sibling code. They are
rejected. Three source hypotheses were followed by a documented reassessment:
the G3 memory-ADD/native-NOP conflict justified bounded CPU and size-policy tests,
not an unrestricted source search or an assembly exception.

There are 25 new complete-owner research-trial compiler invocations:
4 spatial, 6 LISA (including the failed mechanical substitution), 3 HUD and
12 track-loader cases. Each hypothesis stays below eight invocations, including
its fresh controls. Reused controls and immutable evidence are recorded in the
packets. The track-loader family was reassessed after nine invocations, about
67.5 equivalent minutes. Documentation-only commits do not reset exclusions or
create a new compiler context.

## Retained evidence and retry conditions

| Scope | Durable review | Specific retry trigger |
| --- | --- | --- |
| Spatial | `build/spatial-listener-branches-20261129/conclusion.json` and its three linked reviews | Independently supported C pointer/alias/compiler context for native address computation and shared tail, with complete-owner preservation. No added dead LEAs or forced branch encodings. |
| LISA phases | `build/lisa-perspective-local-optimizer-20261129/conclusion.json` | Evidence for the native object/spill/read lifetime or private-ABI compiler context. No unused four-byte slot or removal of the row adapters. |
| HUD rebuild | `build/hud-rebuild-address-association-20261129/conclusion.json` | New evidence for early source snapshots and address/argument scheduling. Do not repeat associative rewrites or enlarge the descriptor from an opaque API type. |
| Track accounting | `build/track-asset-loader-accounting-20261129/conclusion.json` | A newly controlled compiler/ownership or independently supported type mechanism that preserves protected code, data and source forms. Do not repeat the three unsigned-expression variants or globally switch CPU profiles. |
| Track picture / return | `build/track-asset-loader-picture-result-20261129/review.json`, `build/track-asset-loader-lifetimes-20261129/next-mechanisms.json` | The picture snapshot is retained for a fully qualified candidate. The native error-path XOR EAX at offset `0x1F8`, absent from the current void source, supplies a separate return-kind hypothesis; inspect callers and consistently control any public-prototype change. Do not invent a successful return value. |

Representative complete source snapshots remain reachable:

| Candidate ref under `refs/candidates/` | Tree |
| --- | --- |
| `spatial-listener-branches-20261129/candidate` | `d1a68a714596603bc364970ec4072388bb948bf2` |
| `lisa-perspective-signed-value-20261129/candidate` | `e47e5a8ee82fd79df5e2abddc077ec482a56d59d` |
| `hud-rebuild-volatile-descriptor-20261129/candidate` | `5a31d683393f4af5b2fc8381a0bf9633791f32c7` |
| `track-asset-loader-picture-result-20261129/candidate` | `c1d78013174ea77d2290204a10b4841058e5dbe4` |

Authentication, hypotheses, commands, compiler objects, full comparisons and
restoration receipts remain in those batch directories and in
`build/track-asset-loader-cpu-context-20261129` and
`build/track-asset-loader-size-context-20261129`. Referenced files must remain
available at their recorded locations. Expanded scratch checkouts and Wine
prefixes have command lifetime; source snapshots use Git, not new source archives.

All four functions remain unfinished. Original executable layout, literal image
equality, independently reproduced original-identical outputs and native smoke
acceptance also remain unfinished. The baseline source-built image SHA-256 is
`49d3610982fc181327e74fdcbcb23d9ff945c13cfe99e1695521fcec85274c71`;
its successful production link does not certify the original executable.
