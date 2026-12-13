# Validation workflow measurements

## Current behavior and historical measurements

The sections below are chronological checkpoints, not current rollout instructions.
Statements that qualification is pending or the default is serial describe those
checkpoints. Current commands and defaults are maintained in [workflow.md](workflow.md):
automatic selection requires current full-shadow qualification, standalone
verification and completion both default to four workers.
Use `uv run tools/verify_matching.py --full --workers 4` to force the full suite.

The 2026-10-29 review verified a qualified run with 31 executed and 73 retained
contracts; both the run and its qualification had no changed checkout inputs.
That is evidence of unchanged-input reuse, not measured selective feature-change
performance. The selection correction classifies the six exact tracking/export
paths separately, preventing routine progress updates from forcing all contracts.
Explicit dependencies, stale proofs and unknown-input fallback remain enforced.
Shared-builder source edits can still legitimately select the entire suite.
Regression coverage combines a source edit, tracking updates and a requested RVA,
and checks caller selection, unrelated retention and dependency precedence.

The correction passed 117 focused contract, workflow, receipt and tracking tests.
Fresh full run `0006fa0d2dd24be6925891856066c829` passed all 104 contracts in
720.654 seconds with four workers, followed by a passing fidelity audit (467
compilation, 467 emulation and 75 native routine records). This infrastructure
change reconstructs no routines and claims no instruction equality or game parity.
At that checkpoint the changed tools invalidated previous selective qualification.

Full shadow run `69f2e736710e4ff5b37cb861f9f26aaf` then passed all 104 contracts
with a deliberately whitespace-modified `dashboard.html`. Selection classified
that changed output as tracking, proposed retaining 73 contracts and compared
all 73 against fresh execution with no case-signature drift. This renews automatic
selection qualification under the corrected tools. The dashboard was subsequently
regenerated from SQLite; its temporary edit is not a committed artifact.

A read-only planning check in the verifier's exact Python/package environment,
with both the database and dashboard changed and requested RVA `0x56120`, chose
selective mode: 34 contracts to execute and 70 to retain, without full fallback.
This is a planning result, not an additional execution or reconstruction of that
RVA. The diagnostic is `build/workflow/selection-correction-plan-check.json`.
Full-suite behavioral evidence and the fidelity audit remain the validation basis.

## Historical implementation checkpoints

Work is isolated on `codex/validation-workflow-optimization`, based on `e3865ba`.
The original checkout's unfinished input/cheat-matcher feature is separate.
No game routine is reconstructed or promoted by this infrastructure feature.

## Baseline conditions and scope

The cold run began with an empty build directory in the isolated checkout. It
executed the existing in-process contract and all 102 registered contract modules,
using one contract worker and the existing shared builder's eight compile threads.
The host has 16 logical processors and approximately 32 GB of physical memory.
The authentic target fingerprint passed. Original assets are read-only inputs;
native experiments use disposable runtime copies.

The warm run uses the same target, compiler executables, production sources,
contract list and case-generation code. Detailed subprocess/native timing and
per-contract result summaries were added after the cold measurement. This is a
measurement refinement, not a reduction in checks. Build cache hits are observed,
not forced by the `IGNITION_TIMING_LABEL` label.

| Stage | Cold elapsed seconds | Warm elapsed seconds |
| --- | ---: | ---: |
| Full verifier, 103 contracts | 1971.636 | 1909.438 |
| Initial shared build | 3.179 | 0.055 |
| Standalone fidelity audit | 0.620 | 0.606 |
| Export command | 0.805 | 0.803 |
| Independent export consistency command | 1.210 | 1.194 |
| Full staged check | Not measured at cold checkpoint | 6.099 |

Command timings include interpreter/CLI overhead where measured around a command.
Nested stages overlap; their durations cannot be added to obtain total run time.
The cold Python worker's observed lifetime peak working set was 1,633,906,688
bytes; this is not a measurement of total process-tree physical memory.
The measured staged snapshot preparation took 2.186 s and its fidelity audit
1.413 s, within the 6.099 s staged-check total.

The slowest cold contracts were surface blit (172.108 s), menu (164.792 s), sprite
packing (103.321 s), race (96.854 s), memory lifecycle (92.920 s), font load
(86.120 s), file helpers (79.048 s), and Lisa textured parents (62.825 s).

The cold verifier and subsequent fidelity/export checks passed at snapshot
`ccd9cd3bead7c1dabbe7968f6ffd63ce4056ddf4c08727172d7435d20e69f081`.
That checkpoint predates the detailed timing refinement. The warm verifier,
fidelity audit and export checks passed at
`82614ec24192b23fe5010d4cecc0a4defa675d332f07688208a96f3f1be60700`.
All 1,051 latest routine evidence signatures (RVA, kind, outcome, case count and
original routine hash) are identical between the cold and warm stores. Routine
metadata is unchanged. The timing difference is a baseline observation, not a
claimed optimization speedup; execution variation and warmed caches both apply.

| Recorded evidence at the cold checkpoint | Latest routine records | Sum of recorded case counts |
| --- | ---: | ---: |
| Compilation passing | 466 | Not a behavioral case count |
| Differential emulation passing | 466 | 134585 |
| Scoped native execution passing | 75 | 8031 |
| Raw bytes different | 44 | Not applicable |
| Instruction comparison / linked equality | No passing evidence | Not applicable |

Case counts are observations attached to routine records, not unique scenarios:
one integration scenario may exercise several routines. The full verifier also
contains original-only checks documented by its contracts. These measurements do
not establish instruction equality, original compiler identity, or native game
parity. The artifacts remain focused validation DLLs rather than a playable game.

Local diagnostic reports and context are under `build/workflow/`:

- `timings/b182e4b6584649e5810296beac84692e/report.json`: cold full verifier.
- `timings/119697a8a66e41cbb177c14901ca87d7/report.json`: cold fidelity audit.
- `timings/8725b64ae0924f3f810f05f5cb882330/report.json`: cold export commands.
- `timings/174cca3c1b0d407ebe81fd158d5a9087/report.json`: warm full verifier,
  including separate native/command timings and per-contract result summaries.
- `timings/743188ec965d432290757657adac2c74/report.json`: warm fidelity audit.
- `timings/6d6733874c9b45db983859bf8f9de464/report.json`: warm export commands.
- `timings/78fbbd027bac47c3930203154ae9c98c/report.json`: initial full staged check.
- `cold-baseline-context.json` and `warm-baseline-context.json`: source hashes,
  compiler paths/versions and worker settings for comparing the measurements.
- `cold-baseline.db`: local backup of the measured authoritative checkpoint.

## Rollout boundaries

Timing does not update progress or create verification results. Completion audit
reuse is developed separately from the timing commit. Artifact isolation and
worker supervision are not enabled until their complete output/resource inventory
and real serial/concurrent validations pass. Dependency selection and staged-check
reuse remain subsequent phases; full verification is still
`uv run tools/verify_matching.py`.

## Completion audit reuse

Completion now calls the standalone fidelity command's authoritative `audit()`
once. Result requirements and export generation consume that audited snapshot.
Superseded history is audited before compaction; the expected compacted snapshot
ID is recomputed without repeating the audit. An independent export check still
compares actual files, and a fresh final snapshot rereads target, inputs, artifacts
and SQLite. Content guards also cover source/evidence, policy, schema, timing
publisher and export-generator files. Changed inputs abort before an atomic handoff.

`uv run python tools/benchmark_completion.py` measures only the post-verifier
audit/export tail against an already verified, unchanged checkpoint. It does not
execute contracts, create verification results, or certify a completion handoff.
Three alternating samples per variant measured median 1.854 s for the previous
tail and 1.662 s for the guarded single-audit tail, a 0.192 s reduction. This is a
modest local saving, not a measured reduction of the behavioral suite's runtime.
The machine report is `build/workflow/completion-tail-benchmark.json`.

The workflow/timing tests pass 40 cases, including missing/failed/stale results,
verifier failure, history compaction, export drift, target/artifact/database changes,
and source/evidence/export-generator changes during completion. Production C,
builders and verifier contracts did not change in this phase; the fresh full-suite
evidence from the timing phase remains applicable and is re-audited. No RVAs are
invented for this infrastructure change.

## Artifact isolation validation in progress

The first isolated full serial run completed all 103 contracts successfully in
2050.749 s (34 min 11 s), with one contract worker and the existing builder's
internal compilation parallelism. Its timing report is
`build/workflow/timings/84008eb77bb24608a9f0a86cf9951acf/report.json`; durable
contract reports are under
`build/workflow/runs/9448cf2fdd6b4cf2981994f4b1fcc65c/`.

All 103 per-contract lists of RVA, evidence type, outcome and case count are
identical to the warm baseline. All 1051 latest routine result signatures also
match the cold baseline, including routine hashes. Private artifact paths differ
as intended. Compilation, raw byte comparison, emulation and native observations
retain their separate evidence types.

The sampled peak sum of working sets for the owner and owned child processes was
1669570560 bytes (1.67 GB), sampled every 0.25 s; shared pages are counted once per
process. The earlier cold measurement covered only the Python worker and is not
a comparable whole-process-tree memory baseline. Windows Job Object peak memory
counters are also recorded per worker. The isolated serial run is slower than the
1909.438 s warm baseline; isolation overhead is therefore visible and must be
included when judging any concurrency benefit.

After that run, result recording was strengthened to read the builder's complete
literal `_BUILD_INPUT_PATHS` declaration rather than a separately maintained
subset. This includes race, memory and shared production inputs. A header mutation
regression demonstrates that a builder-dependent result becomes stale. That
recording change requires fresh evidence; it does not relabel the serial results.
The full two-worker comparison is in progress. Default execution remains serial
until concurrent repeatability, case parity and resource measurements pass.

The first two-worker attempt (`835103a2cee2411e8d1a081ad300c318`) failed during
startup of `verify_mem_calloc`: Windows transiently denied reading the atomically
published ownership handshake. The suite manifest records failure and the parent
never reached authoritative result recording. This attempt is not a passing
concurrency measurement. Handshake reads now retry only missing/access-denied
bytes within the existing 60 s startup deadline; malformed JSON or a mismatched
token still fails. Focused tests cover access denial and invalid tokens, alongside
actual Windows descendant cleanup. A fresh full two-worker attempt is required.

The second two-worker attempt (`38bea39d4c484aef901614becb9af41f`) encountered
the same Windows transient access denial in the reverse handshake (`.go`), while
starting `verify_mem_pools`. Its failed worker and suite reports remain available;
authoritative recording was not reached. Both handshake directions now use the
same bounded publication reader. Twenty-six isolation tests pass, including
transient read denial in both directions, timeout behavior, invalid tokens and
actual Windows descendant cleanup. Neither failed attempt demonstrates a passing
concurrent suite or a timing improvement.

The next two-worker full run (`388e9774267f44d29bda4cc8a2e5ef60`) passed all
103 contracts in 1091.892 s (18 min 12 s). Contract/RVA/evidence/outcome/case
signatures match both the 2050.749 s isolated serial run and the 1909.438 s warm
baseline. This is a 958.858 s reduction against isolated serial (46.8%) and
817.546 s against the earlier warm baseline (42.8%). These are local individual
runs, not statistical estimates. The sampled process-tree peak was 1787416576
bytes, compared with 1669570560 bytes in isolated serial (about 7.1% higher).
Sampling interval and accounting were identical. No resource sampler error was
reported. The standalone fidelity audit passed after this run.

The timing report is
`build/workflow/timings/b36407e3cdfe4a1289121b82ab39da2c/report.json`.
`build/workflow/serial-vs-concurrent-2.json` and
`build/workflow/warm-vs-concurrent-2.json` contain diagnostic comparisons. Reproduce
with `uv run python tools/contract_comparison.py BEFORE_REPORT AFTER_REPORT`;
this command rejects incomplete or failed reports and never writes validation
results. A repeat full concurrent run with unchanged inputs is still required
before concluding that execution is repeatable.

The unchanged-input repeat (`e747733c06dc475eb2c3869ead6aeb33`) passed all 103
contracts in 1094.037 s (18 min 14 s). Its complete contract case signatures are
identical to the first passing concurrent run; elapsed variation was 2.146 s.
Sampled peak process-tree working set was 1755303936 bytes (1.76 GB). No DLL
replacement, locking or stale-artifact failures occurred in either passing run.
The repeat timing report is
`build/workflow/timings/1401c015e5b3475390451bc8c9c4f70e/report.json`; the comparison
is `build/workflow/concurrent-repeat-comparison.json`. Fidelity audit, export
generation and independent export consistency passed after the repeat. Current
results retain 466 compilation passes, 466 emulation passes and 75 native passes;
44 raw-byte differences remain separate and no instruction equality is claimed.

Phase 3 exposes `uv run tools/verify_matching.py --full --workers 2` for the
measured concurrent execution. `--workers 1` forces serial execution; accepted
bounds are 1 through 4, with the default conservatively remaining 1. Only two
workers have been measured with full real suites. This phase does not enable
selective completion or staged-check receipts.

## Contract registry and shadow proof foundation

The registry initially covered all 103 dispatcher contracts and declares their RVAs,
production/header inputs, harness dependencies, compiler/target inputs, state
owners, generated fixture owners, evidence kinds and resource requirements.
Worker reports capture the complete declared input hashes before execution and
check them afterward. SQLite metadata anchors an immutable complete-contract
manifest; snapshot freshness, the standalone auditor and staged evidence
attachment follow its report/configuration/artifact closure. Retained receipts
preserve original execution identity and time. Old reports cannot acquire fresh
input attestations retrospectively.

Full run `61b63124d511458fafdef195e4ded18c` passed all 103 contracts, with the same
contract/RVA/evidence/outcome/case signatures as the Phase 3 full run. It took
1120.684 s, including input proof and manifest work. Diagnostic fingerprint
measurements ran concurrently, so this is not a controlled performance comparison.
The standalone fidelity audit and export generation/consistency checks passed.
Audit time was 7.450 s, including the complete contract proof closure.

Its timing report is
`build/workflow/timings/a771b32194e24211af9cfe784930a937/report.json` and its
immutable reports/manifest are under
`build/workflow/runs/61b63124d511458fafdef195e4ded18c/`. The first shadow decision
retained zero contracts because no prior authoritative manifest existed. A
comparison that retains zero contracts is not proof of selective execution safety.
Full completion remains mandatory. Further full-run comparisons and actual
selective execution remain necessary before enabling selective completion.

The current inventory still records 466 compilation passes, 466 differential
emulation passes, 75 scoped native passes and 44 raw-byte differences. Instruction
equality and native game parity remain unproven. This infrastructure work does not
reconstruct routines or add affected RVAs.

## Four-worker measurement and selective scheduling gate

Full shadow run `c2ff1c1817594dedbf8b8b792a4f0a28` passed all 103 contracts with
identical case signatures to the preceding two-worker full run. It took 669.790 s
(11 min 10 s), versus 1120.684 s (18 min 41 s), a 450.893 s reduction (40.2%).
Sampled peak process-tree working set rose from 1752346624 to 2289692672 bytes
(1.75 to 2.29 GB). The configuration/code evolved between runs and diagnostic
receipt tests ran during the four-worker sample, so this is a local observation;
the next unchanged-source full comparison will also check repeatability.
The standalone fidelity audit passed after the four-worker run.

Reports are `build/workflow/timings/76597039b7484b829f724401c333625a/report.json`
and `build/workflow/phase4-two-vs-four-workers.json`. Completion exposes bounded
`--workers 1..4`, defaulting to the measured four-worker setting; `--full` forces
every contract. Desktop locks remain active. Counts do not imply instruction
equality or native game parity.

Automatic selective scheduling requires an immutable full-shadow qualification
that actually compared retained contracts. Zero-retention comparisons cannot
qualify. Current policy/tools, registry, compiler/target configuration, historical
reports and artifacts must still agree. Selected contracts alone create fresh
SQLite rows; retained proofs preserve authoritative lineage, execution IDs and
timestamps. Staged checks include both current proof artifacts and the historical
qualification files. Changes or missing qualification fall back to full execution.
Real qualification and selective-run validation remain pending at this checkpoint.

## Lighter certified iteration rollout (2026-11-03)

The rollout starts at decomp checkpoint `56e9bae3ab00b07767a2302505077100c856c6a8`,
after the reconstruction agent completed its feature and released the checkout.
It changes validation tooling, tests, documentation and managed outputs; it reconstructs no game routines.

The matched baseline verifier took 79.85 minutes with one worker.
The historical workflow completion took 86.54 minutes including its maintenance tail;
speed ratios below use the verifier command only. New runs use four workers.
All runs retain the same 145-contract coverage and 1,417 ordered routine/evidence/outcome/count signatures.
Retained proofs keep their original execution identities and timestamps. Native contracts execute freshly.

| Measurement | Minutes | Speed ratio | Compiled / reused targets | Executed / retained contracts | Peak aggregate RSS (MiB) | New retained MiB | Reduction |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Baseline full | 79.85 | 1.00× | Not recorded comparably | 145 / 0 | 2950.4 | 158.62 | — |
| full-v5 | 31.36 | 2.55× | 538 / 2043 | 145 / 0 | 3235.9 | 87.18 | 45.0% |
| shadow-v5 | 31.98 | 2.50× | 538 / 2043 | 145 / 0 | 3111.1 | 85.56 | 46.1% |
| leaf-v5 | 15.58 | 5.13× | 300 / 789 | 58 / 87 | 1632.6 | 48.21 | 69.6% |
| menu-v5 | 31.73 | 2.52× | 494 / 1879 | 101 / 44 | 2656.2 | 83.58 | 47.3% |
| unchanged-v5 | 15.97 | 5.00× | 299 / 787 | 57 / 88 | 1351.8 | 46.77 | 70.5% |

The table measures new retained bytes before the redesigned retention collection.
These include new content-addressed objects, loose run/timing files and storage manifests.
They exclude the bounded rebuildable compiler cache, filesystem allocation overhead and one-time measurement files.
The baseline is reconstructed from immutable-object publication times and independently matching prior inventories;
new measurements use prospective before/after object inventories. Per-run inventory footprint is a separate metric.
RSS samples sum the owner and owned process groups at 0.25-second intervals, count shared pages per process,
and exclude detached Wine services. These are individual local measurements, not statistical estimates.

The leaf experiment appends a neutral C89 comment to `screenshot.c`; the menu experiment then changes only
`menu.c` by a neutral comment. The repeat keeps those certified inputs unchanged. Exact original source bytes
were restored byte-for-byte, then full run `f9e30f5606cc40d7a16875f6bab8d123` passed all 145 contracts
in 32.49 minutes. Every successful run removed its private temporary files.

Machine-readable measurements and compilation provenance are under `build/workflow/redesign-*-summary.json`.
The final cleanup accounting and protected-evidence storage floor are recorded separately in
`build/validation-store/maintenance-reports/redesign-final-status.json` after collection.
That floor is distinct from recent diagnostics, rebuildable cache and unmanaged historical captures.
Post-collection attributable growth is reported separately; it does not replace the pre-collection measurements above.

- `full-v5`: run `a8ca414cb5044169b10297784a4ceb8b`, timing `build/workflow/runs/83cc23c0758c410da39deb6391d3705b/timing-report.json`.
- `shadow-v5`: run `39b542096c1a48eb92842dc062b2a55d`, timing `build/workflow/runs/6b6007f644614313991b17de78e60db6/timing-report.json`.
- `leaf-v5`: run `01548e9c3c944d319e8ce7353d936bea`, timing `build/workflow/runs/eff15baed1aa47c6a114d8d43ea6b298/timing-report.json`.
- `menu-v5`: run `55e1edbb416644bdbb385f24fef06123`, timing `build/workflow/runs/8546f64245cd4e84b0601f558e18fb92/timing-report.json`.
- `unchanged-v5`: run `3dd61a9b52624da990dd4bd0a7c70bf4`, timing `build/workflow/runs/84e1d0ad19a241109f858957e089cf28/timing-report.json`.

After measurement, trailing blank lines were removed from two modules (identical Python ASTs),
and the staged snapshot/receipt checks were corrected for declared original asset inputs and both sides
of shadow evidence. These changes do not alter verifier cases, assertions or build/cache recipes.
Certification and full-shadow qualification are renewed under the final exact file hashes, with results in
`build/workflow/redesign-publish-full-summary.json` and `build/workflow/redesign-publish-shadow-summary.json`.
