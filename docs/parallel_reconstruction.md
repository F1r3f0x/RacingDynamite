# Historical parallel reconstruction protocol

**Archived; not active instructions.** This protocol accompanied the former
parallel experiment and is retained for historical receipts. The active workflow
is [workflow.md](workflow.md) and [AGENTS.md](../AGENTS.md). The role assignments,
delegation and concurrency instructions below are historical and must not be
applied as current configuration.

The experiment runner and companion queue/storage commands introduced with this
protocol are retired from the current checkout. Their recorded versions remain
available in Git for reproducing historical receipts; they are not the recovery
workflow.

---

# Former parallel C/C++ reconstruction protocol

This protocol changes coordination and experiment cost, not the byte comparator,
protected matches, source-form preservation, original data or completion target.
Read AGENTS.md, workflow.md and c_first_matching.md first. The integrator remains
responsible for a source-built executable literally equal to authenticated
IGN_WIN.EXE; a worker's successful experiment is not accepted reconstruction.

## Models and ownership

| Role | Model / effort | Scope |
| --- | --- | --- |
| Integrator | gpt-6.1-sol / high | Queue, cross-owner reasoning, review, shared changes, canonical validation, tracking and commits |
| difficult_recovery | gpt-6.1-sol / high | Compiler, ABI/x87, type and large-function hypotheses |
| bounded_recovery | gpt-6.1-terra / high | Evidence-backed, narrowly scoped C/C++ recovery |
| evidence_experiment | gpt-6.1-terra / high | Authenticated evidence, controlled experiments and storage/timing audits |

.codex/config.toml configures the main default and three worker roles. Its limit
of three spawned threads excludes the primary integrator. Do not nest worker
spawns. New configuration is for sessions that load the trusted project config;
it does not change the model of an existing chat or override an explicit client
selection. Where the harness accepts model overrides rather than named roles,
pass the model and high effort explicitly and provide the bounded packet context.
Do not silently substitute a different model if a requested model is unavailable.

Only the integrator writes the shared decomp checkout, database, generated
tracking, addresses, shared headers/options, index, refs and commits. Workers may
edit assigned files in isolated candidate locations. They return a patch or
reachable source snapshot and proof; they do not commit to decomp or use
`--record`, workflow completion or export commands against the shared checkout.
Other tooling implementations can be delegated disjoint new files explicitly,
with the integrator reviewing and qualifying the combined result.

Use up to three workers when independent packets exist; do not manufacture work
to fill slots. Start with at most two concurrent compiler-heavy tasks, increasing
only after measuring memory, storage and throughput. A worker can inspect or
prepare its next hypothesis while another compiles. Reserve the shared Ghidra
project for one identity-first session at a time; distribute authenticated read
receipts to workers rather than opening it concurrently.

## Queue and packet

Use tools/reconstruction_queue.py for an advisory, byte-based view of the exported
inventory. It does not refresh or certify tracking. Verify the actual current
state before accepting a queue item. Prioritize complete code-range union bytes
still needing matching C/C++, useful dependency families, quality of evidence and
reusable compiler/type discoveries. Keep differing bytes/functions separate from
already-matched assembly debt; never add overlapping ranges twice or count vendor
runtime as recovered game source. A small shared ABI fix can outrank a large
routine when real consumers establish its impact. Do not invent success odds.

Every assignment states:

- Baseline commit/tree and frozen input context; module, complete source/header
  paths, assigned RVAs and original complete ranges/fingerprints.
- The actual instructions, callers/callees and data evidence; historical C/C++
  confidence remains separate from the chosen experimental frontend/linkage.
- One falsifiable hypothesis and first mismatch class: control flow, ABI/type,
  instruction selection, register/stack placement, memory order or x87 precision.
- Allowed candidate files, protected sibling functions/storage/publics/frames,
  relevant tests, trial/time/storage budgets and expected return artifacts.
- Ownership of shared prerequisites and any original address/extent still unknown.

Workers may propose shared changes but must send them to the integrator. A shared
header/profile/map change invalidates affected packet contexts; rebaseline or
explicitly retain the old results as historical. Workers never guess decorated
identities, addresses, extents or declaration padding to make comparisons pass.

## Bounded experiments and common receipts

Use tools/reconstruction_experiments.py for validated packets and durable trial
receipts; consult its --help for the supported operations. It uses the existing
strict comparison machinery and experimental reports, not a second matcher or
an alternate progress database. Do not import helper functions by executing old
build drivers. Keep records small and machine-readable.

The initial runner budget is eight trial invocations per hypothesis, including
unchanged/path/frontend controls. Reassess after approximately60
minutes of equivalent trials. After three unsuccessful hypotheses on a target,
record the concrete cause and rotate to an independent packet. New evidence or a
reusable compiler discovery can justify an extension; write the reason before
extending. Local renames, permutations and moving the same failure to a new folder
do not reset the limit. These limits allocate effort; they do not prove that a
function was originally assembly or permit leaving it out of the final target.

Bind baseline context separately from each candidate's source/object hashes.
Record source/header paths, include and definition order, frontend, linkage,
flags/processor, compiler-process boundaries, toolchain/host and complete owner.
Path changes require an unchanged control in the new context. Whole-unit builds
must preserve protected sibling code/references, backing, publics and frames;
intended target changes must agree with authenticated original requirements.
Different or blocked outcomes remain unfinished even if their lengths agree.

Each terminal receipt retains the real command/exit status, timing, full target
comparison, sibling losses, storage/frame findings, concrete conclusion and hashes
of referenced artifacts. A start receipt, lock or deadline is not a terminal
result. Poll the actual confirmed process/session; do not restart on observation
timeout. Setup failures and budget exhaustion remain explicit, never a success.
Check the ledger before repeating a hypothesis and share transferable findings.

The initial common runner qualifies candidates in the integrator's canonical
checkout. Workers normally return a patch/proposed complete source and
authenticated evidence; the integrator applies one candidate at a time and runs
these trials. Independent worker builds require their own explicit context and
durable artifact handoff before scratch cleanup. The runner does not create or
retain a worker checkout or promote temporary artifact paths automatically.
Conservative raw storage/public/frame checks can reject a legitimate target
transition; retain that result for original-evidence review instead of weakening
the check or treating it as adoption.

Typical commands after a fresh committed baseline build/comparison are:

```sh
uv run python tools/reconstruction_queue.py --limit 3
uv run python tools/reconstruction_storage.py --workers 3 --check-dispatch
uv run python tools/reconstruction_experiments.py freeze \
  --baseline-manifest build/matching/BASE/build.json \
  --baseline-comparison build/matching/BASE/comparison.json \
  --owner decomp/src/mem.c --target-rva 0x5b080 \
  --candidate-path decomp/src/mem.c \
  --hypothesis build/CAMPAIGN/hypothesis.json --output build/CAMPAIGN/packet.json
python ../run-build-scratch.py --private-wine -- uv run python \
  tools/reconstruction_experiments.py run --packet build/CAMPAIGN/packet.json
uv run python tools/reconstruction_experiments.py status
```

BASE/CAMPAIGN are actual retained paths, not literal arguments. Hypothesis JSON
requires id, statement, first_mismatch, change, frontend (C/C++/mixed), linkage,
historical_language_confidence (unknown/inferred/confirmed), context_control and
evidence (repository-relative path to SHA256 map). Freeze a new packet for each
candidate while retaining the same stable hypothesis identity. The runner does
not reset its budget for new receipt paths or another build of the same baseline.
Use --help for reassessment evidence and timeout/charged-budget controls. Charged
equivalent seconds are an allocation limit; actual elapsed time is recorded
separately and must not be reported as inferred model usage or measured analysis.
The calibration corpus has its own existing bounded controls and is unchanged.

## Validation and integration

| Scope | Required validation |
| --- | --- |
| Candidate experiment | Authenticated evidence, complete-owner build, strict focused comparisons and protected sibling/data/public/frame checks; relevant fixture tests |
| Existing function bodies only | Named relevant tests, full preservation workflow,25-case calibration, fidelity/database audits, exports, production-link checks and fresh normal commit hook |
| Workflow/tools/model configuration, shared ABI/types/layout, compiler/libraries, ownership/address maps, metadata producers or database migration | Full unittest suite plus the full preservation/calibration/audit/export/link/hook requirements |
| Uncertain scope | Full unittest suite and full gates |

The source-only tier applies only to existing owned function-body changes and
their associated evidence/generated comparison records. It is not an exemption
for changing prototypes, global data, shared records, flags or metadata. Record
the exact test commands and why they cover the change; do not silently run zero
tests. Run the full suite at least every three accepted source-only batches,
before a significant native acceptance milestone, and for final certification.

The integrator reviews the patch and actual referenced objects, applies it in
canonical production paths, and repeats complete-owner comparisons. Candidate
proofs never replace integration checks. Batch related changes where ownership
and evidence are coherent, especially shared fixes that would otherwise each pay
the full infrastructure gate. The integrator appends genuine comparison evidence
to SQLite only after the applicable current checks; worker ledgers are research.

Freeze production/policy/test inputs for the validation run. Independent checks
can overlap while the same reviewed tree remains frozen; source changes require
appropriate fresh runs. Run workflow completion, required tests, calibration,
audits, exports and production link, then stage explicit files and commit normally.
The existing pre-commit hook runs tools/workflow.py check --staged on the actual
index and always performs a fresh build/regression/export gate. A separate manual
check is optional for review; it is not routinely duplicated before the same hook.
Run the normal git commit itself under the workspace scratch launcher so its
hook inherits disk-backed command-lifetime scratch. When run manually, use the
same launcher as described in workflow.md.
Do not bypass the hook, cache its success across trees, or merge experimental
objects into production to avoid a rebuild. Check exports and clean state after
commit. Do not push, squash or rewrite history unless separately instructed.

## Reporting and pilot

Report commit/snapshot, matching functions and code-range union bytes by C/C++,
hybrid and assembly form, differing/blocked counts, original executable equality,
and native/reproducibility limitations. Distinguish a new byte match from replacing
an existing assembly match with high-level source. Compiler runtime stays external.

Measure per-packet trials, accepted high-level bytes, time, usage when actually
available, preservation failures, repeated hypotheses, retained bytes and scratch
high-water usage. Unknown usage is unknown, not an estimate. Pilot two independent
recovery packets with a third evidence/compiler investigation; compare actual
throughput and integration failures before expanding concurrency or budgets.
Full production equality, two clean identical builds and required native smoke
checks remain the final completion conditions.
