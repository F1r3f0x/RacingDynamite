# Byte-matching workflow

The active target is the standard Windows IGN_WIN.EXE. The baseline before this
migration is Git tag `migration/bytematching-baseline-20261106` (f37a089).
The accepted goal is an identical executable. Old behavioral contracts and their
completion receipts are retired; their SQLite records remain historical.

## C/C++ source recovery and language hypotheses

Compiler-generated C/C++ matches are the primary milestone. Preserve all established
relocation-aware matches while replacing whole assembly implementations with matching
C/C++ in complete production owners. Assembly and hybrid matches remain protected but
unfinished high-level recovery. C/C++ without inline assembly, C/C++ with inline assembly
(including empty barriers and assembly-bearing macros/helpers), assembly bodies and
unknown forms have separate counts and range-byte unions in every export. This is
conservative lexical accounting, not proof of original source text or language.

Evaluate C and C++ per module/translation unit; mixed-language ownership is allowed.
The current /TC profile is a reconstruction choice, not a historical conclusion.
Either frontend may be tested in controlled complete-owner experiments. Record the
frontend, linkage hypothesis, evidence and historical-language confidence separately
(unknown, inferred or confirmed). Authenticated original compiland language records
can establish a language; application-specific classes, decorated interfaces, RTTI
or exception metadata can support an inference. Separate SDK/runtime contributions.
Filenames, our own compiler symbols and Ghidra pseudocode cannot establish the
original language. Neither a C match nor a C++ match proves the historical source.
Do not switch all owners on an assumption. Production adoption must preserve all
matches and validate actual emitted symbols, calling conventions, initialized/zero
storage, layouts and linkage. Keep unsuccessful frontend trials as concrete evidence,
including compile errors or unresolved decorated symbols; do not invent aliases.

The ownership gate scans both .c and .cpp files, including unowned duplicates;
either frontend still requires one definition in the declared complete owner.
Known external C runtime declarations must retain their SDK C linkage when seen
by C++ owners. This does not set the language or linkage of game functions. A
successful C++ compilation with unresolved decorated identities remains unfinished.

Completion and the actual-index gate derive the baseline forms from committed HEAD
sources/headers and reject assembly-free-to-hybrid/assembly or hybrid-to-whole-assembly changes
among accepted matches. The byte comparator, all prior range/data/frame assertions
and default-library ownership checks remain strict. Failed ordinary C/C++ experiments
are recorded as unfinished; near-matching extents do not justify new assembly bodies.
Positive original ABI/assembly evidence is required for a new documented exception.
No instruction payload, padding or unused production declaration is a matching aid.

Use the twenty-five-function corpus and controlled complete-owner experiments described
in [the high-level source campaign](c_first_matching.md):

```sh
uv run python tools/compiler_calibration.py
```

The pilot records two fresh baseline builds, strict whole-function comparisons,
path/declaration context, /TC and /TP frontend hypotheses, and bounded flag experiments.
Frontend controls keep the same source and declarations; C++ compile or name-linkage
failures do not establish that the original was C. The pilot never changes production
sources, options, ownership, data, comparison rules or tracking claims. A candidate
match is experimental until the full workflow and source/data/link gates pass.
ReproBit's compiler-state investigations inform the pilot; its optional donor,
instruction rewrite and binary-surgery paths are not enabled or adopted.

## Setup and commands

The candidate toolchain is the portable Visual C++ 4.2 distribution at
https://github.com/itsmattkc/msvc420, pinned to the revision and file hashes in
`decomp/toolchain.lock.json`. Its compiler reports 10.20.6166. Place it at
`../toolchain/msvc420` or set `IGNITION_VC42` to the installation directory.
On Linux install/use an existing Wine; the default isolated prefix is
`../runtime/wine-msvc420`, overridable with `IGNITION_MATCH_WINEPREFIX`.
No package manager installation or modern compiler fallback is performed.

On x86-64 Linux, build the primary linker's execution host once with
`uv run python tools/build_link_host.py`. The script verifies its SHA-256
before installing it alongside the compiler under
`../../runtime/ignition-link-host/wibo` relative to the compiler directory.
The production link uses Microsoft's locked LINK.EXE, checks its raw output
and records the execution host. See the [host build environment and raw
debug record evidence](ghidra/windows_vendor_runtime_policy.md#raw-linker-debug-metadata).

The two orphan renderer instruction spans have a separate, narrow semantic
assembly producer in decomp/metadata/renderer_fragments.asm. Their 16-bit
address-size load is rejected by VC4.2 inline assembly. The installed Linux
GNU Binutils2.47 assembler/objcopy pair is hash-locked in
decomp/toolchain.lock.json; other hosts require an authenticated tool pair.
This changes no C/C++ compiler or flags. The whole source unit, complete
175-byte output, metadata-only COFF adaptation and final linked adjacency
are checked by tools/renderer_fragments.py. No instruction payload, byte
directive, donor, padding, instruction patch or function-match credit is used.
See docs/ghidra/windows_renderer_fragment_assembly.md.

If a host upgrade changes a locked renderer runtime library, preserve the lock.
Prepare the exact hash-checked library under
`../runtime/renderer-binutils-2.47/usr/lib`, with its SONAME symlink pointing to
that file. `tools/run_pinned_renderer.py` overlays this shared runtime read-only
in a private mount namespace, verifies all locked files and actual ELF dependency
resolutions, and runs the foreground command without changing host libraries.
For example, run the ordinary actual-index check and normal commit hook with:

```sh
python ../run-build-scratch.py -- uv run python tools/run_pinned_renderer.py -- uv run python tools/workflow.py check --staged
python ../run-build-scratch.py -- uv run python tools/run_pinned_renderer.py -- git commit -F MESSAGE_FILE
```

In a Linux workspace with the scratch launcher, a plain `git commit` enters the
guard automatically. The hook uses an installed pinned renderer runtime when present.
It inherits an enclosing launcher and its selected Wine prefix. Use
`python ../run-build-scratch.py --private-wine -- git commit` for an isolated prefix.
The same renderer prefix applies to completion, calibration, tests and production linking.
The installed bubblewrap is mount setup only; the assembler, converter, runtime
hashes and complete output comparisons remain unchanged. See the
[exact zstd restoration evidence](ghidra/windows_menu_flip_c_recovery.md#build-environment-prerequisite).

```sh
uv run python tools/workflow.py install-hooks
uv run python tools/workflow.py targets
uv run python tools/workflow.py targets --nonmatching-only --limit 20
uv run python tools/build_decomp.py --profile matching
uv run python tools/verify_matching.py --rva 0x5b1f0
uv run python tools/verify_matching.py --all
uv run python tools/workflow.py complete
uv run python tools/verify_fidelity.py
uv run python tools/db.py update --check
uv run python -m unittest discover -s tests
# After staging explicit files:
python ../run-build-scratch.py -- uv run python tools/workflow.py check --staged
```

Build and comparison return nonzero for compile failures, differences or blocked
functions. Workflow completion can record honest partial progress, but refuses a
regression of a match in HEAD. The staged hook checks out the index into an isolated
snapshot, checks exports, recompiles complete modules and checks current claims and
HEAD matches. It does not certify unmatched functions or use old success receipts.

A function edit uses the existing module preflight arguments. `complete --rva`
checks that requested functions are in the reconstruction queue, but conservatively
rebuilds the full queue to protect shared headers, globals and toolchain consumers.

## Evidence and boundaries

### Predeclared recovery experiments

Use the existing target view and preflight before preparing a trial. Retain original
instructions, callers, data/ABI evidence and the relevant compiler calibration. State
uncertainties in types, aliasing, declarations, owner boundaries, debug/path context
and frontend/linkage. Historical-language confidence remains separate. Inspect a
first mismatch before trying another spelling; do not repeat an identical-output
hypothesis without new evidence. A control may explicitly predict unchanged output.

Write a specification under a unique `build/` directory. This minimal example is a
schema guide, not evidence or an executable trial; replace every placeholder:

```json
{
  "schema_version": 1,
  "root_rva": "0x...",
  "owners": ["decomp/src/OWNER.c"],
  "allowed_input_changes": ["decomp/src/OWNER.c"],
  "hypothesis": "Evidence-backed cause of the first mismatch",
  "first_mismatch": {"rva": "0x...", "description": "Offset, original instruction and candidate difference"},
  "prediction": {"rva": "0x...", "kind": "code_changes", "description": "Specific instruction/allocation expected to change"},
  "compiler_context": {
    "frontend": "C",
    "linkage": "Evidence-backed interface hypothesis",
    "historical_language_confidence": "unknown",
    "assumptions": ["Type, compiler-context and ownership assumptions, including uncertainties"],
    "calibration_evidence": ["build/TRIAL/calibration-review.json"]
  },
  "evidence": ["build/TRIAL/original-evidence.json"],
  "ordering_evidence": ["build/TRIAL/scope.json"],
  "dependencies": []
}
```

The `targets` command joins retained experiment plans under `build/*/plan.json` to
the displayed RVAs. Supply `--blocker-plan build/TRIAL/custom.json` for a plan
written to another path. It reads declared dependencies and hash-bound earlier-target
blocker records, prints their evidence and revisit trigger, and keeps the original
ranking. JSON rows include changed input paths. The comparison includes the owner,
other explicitly reviewed owners, shared headers, tools and recipes. A copied-forward
blocker uses the source record's tree or baseline commit. Missing baseline history
gives an unknown input status. Missing or changed evidence produces a warning.

If production tracking is stale or missing, milestone target selection and
experiment planning stop. Run `workflow.py complete` under the workspace
launcher, then rerun the original command to resume from the selected parent.
The unrestricted `targets` display remains available for diagnosis.

During the differing-function milestone, `experiment-plan` freezes the same full
view as `targets --nonmatching-only --json`, including unranked entries,
input status and blocker warnings. The milestone JSON includes every ranked
target unless you supply an explicit display limit. Both commands accept
`--blocker-plan` for custom plan paths. Use `experiment-plan --all-targets`
when planning against the unfiltered high-level backlog.
A standalone `build/TRIAL/blocker.json` can be used immediately. Supply its
`rva`, `owner`, `reason`, `revisit_trigger`, reviewed `candidate_snapshot.tree`
or `baseline_commit`, and an `evidence` object mapping paths to SHA-256.
Both views check the backing files before displaying the record. Planning
binds records for requested RVAs, declared evidence, and the backing of explicit
ordering blocker records. The full ranked view is a historical snapshot of the
decision. Refresh targets to see later changes elsewhere. Previously frozen
plans retain their original integrity requirements.

To resume a useful partial, select its verified review once:

```sh
uv run python tools/workflow.py experiment-continue --review build/TRIAL/review.json
```

The selected partial appears on that RVA in the targets view. Planning with no
explicit parent freezes its review, source tree and complete-owner manifest.
A retained exact integration candidate takes precedence. Selecting a different
partial later affects future plans only. A broken selected proof is reported
on refresh and blocks default resume for that RVA. Production remains the
reference for protected siblings. A partial earns no match credit.

To test a move between existing production owners, list both paths in `owners`
and predeclare each moved function in the experiment spec, for example:

```json
"ownership_moves": [
  {"rva": "0x19BD0", "from": "decomp/src/race.c", "to": "decomp/src/track_placements.c"},
  {"rva": "0x20090", "from": "decomp/src/race.c", "to": "decomp/src/track_placements.c"}
]
```

List all edited sources, headers and recipes in `allowed_input_changes`. Freeze
the baseline before editing. In the candidate, update each declared tracking
row with `db.py` and include the corresponding `database/decomp.db` in both
source snapshots. The plan permits only those source paths and the associated
destination module IDs to change in the inventory. Review compares each moved
body across its two objects and checks every inventoried function in both
complete owners. The resulting report is diagnostic.

Each dependency has `rva`, `reason`, `revisit_trigger` and an `evidence` path list.
An optional `private_abi` object requires text fields `inputs`, `outputs`, `live_flags`,
`continuation`, `minimum_assembly_boundary`, `high_level_scope`, `revisit_trigger`
and a `positive_evidence` path list. This records a technical boundary; failed ordinary
C trials do not prove that boundary or authorize a new assembly exception. Inferred
or confirmed historical language also requires a separate `language_evidence` list.

Build and compare every function in the declared complete owners with the current
production inputs. Preserve a reachable immutable `refs/candidates/...` baseline
tree containing the entire input closure. Use an alternate index under launcher
scratch for snapshot creation; leave the actual index for deliberate final staging.
Then run, with the workspace launcher and pinned-renderer prefix shown above:

```sh
uv run python tools/workflow.py experiment-plan --spec build/TRIAL/spec.json --baseline build/matching/BASE/build.json --source-ref refs/candidates/TRIAL/baseline --output build/TRIAL/plan.json
# Make only the declared edits; retain their complete closure in a new candidate ref.
uv run python tools/workflow.py experiment-build --plan build/TRIAL/plan.json --source-ref refs/candidates/TRIAL/candidate --output build/TRIAL/review.json
uv run python tools/workflow.py experiment-summary --review build/TRIAL/review.json --output build/TRIAL/summary.json
```

For a follow-up edit, declare the exact parent candidate in the spec before
compiling. Use its complete-owner build manifest and immutable source ref:

```json
"parent_candidate": {
  "manifest": "build/matching/PARENT/build.json",
  "source_ref": "refs/candidates/PARENT/candidate"
}
```

Keep `--baseline` and `--source-ref` on production. The plan verifies the
parent's source closure, comparison, owner objects and hashes. List the trial's
edits in `allowed_input_changes`. If other inputs differ between the frozen
parent and production, planning reports their paths and the required parent tree.
Under the workspace launcher, materialize the unchanged parent sources at their
canonical compiler paths with the reported background inputs at their current
production versions. Run `uv run python tools/verify_matching.py --rva 0xRVA`
with at least one RVA per planned owner. A differing root is expected in this
control. Pass its emitted `build.json` to `experiment-plan --parent-control`
alongside the original production baseline. The planner checks the complete
input closure, actual compiler commands, function bytes and relocations, data,
frames and public symbols across all planned owners. It pins both versions of
each inherited input and the control artifacts. A change to a pinned input
requires replanning. The review records the control separately from trial edits.
The prediction uses the parent’s complete function bytes and references.
The review records the parent delta in `parent_comparison`, the comparison with
the authenticated original in `candidate_functions`, and lost production matches
in `production_regression`. A sibling that already differed in the parent can
still be a production regression. A first trial without a parent uses production
as the prediction reference. The `reference` field identifies which was used.

Run `experiment-summary` after writing the trial's causal review. Each
summary row includes `code_changed` (effective bytes or relocation references),
`specific_hypothesis` (the predeclared prediction and the reviewer’s verdict)
and `production_regression` (lost production matches). An unmeasured prediction
has a null code-change result when the runner could not measure the change.
A pending verdict can be picked up later by writing a summary to a new output.

For a standard `review.json`, the command reads the existing sibling
`causal-review.json` and, when needed, `outcome.json`. Include
`review_sha256` or the exact `candidate_snapshot` and, for a parent trial,
`parent_snapshot` in the causal review. Historical `candidate` and `parent`
snapshot fields also work. A custom review filename requires the sidecar to
identify that review by its `review_sha256`. A separate outcome with no snapshot must be jointly
hash-pinned with the candidate-bound causal review in the root's retained blocker
record. The summary records the SHA-256 of the evidence it used.

Use the review's existing `specific_prediction_confirmed` boolean and
`observation`, or its authored outcome text. Explicit verdict labels such as
`Rejected:` and `Partial:` are retained. Unlabelled prose is reported as
`reviewed` with its original wording. Without a bound verdict the hypothesis
is `pending`; an invalid or unmeasured experiment is `unmeasured`. For the
Game_WindowProc signed-switch trial, the byte change at +12 satisfied the
generic code-change prediction, the JA-to-JG change rejected the signed-switch
hypothesis, and all 17 protected production matches survived.

The plan binds evidence/artifact hashes, the current input closure, source tree and
target-order view before source changes. Review uses the normal pinned production
build and strict comparator on every inventoried function in each declared owner,
without recording matches in SQLite. Include all affected owners when editing shared
headers. The specification declares the expected frontend; it does not override the
production recipe. Use the existing calibration tool for controlled frontend/options
probes. Mixed-frontend experiments need separate plans for each frontend. Candidate
and baseline refs and report-referenced files must remain reachable and unchanged.

Diagnostics separate complete instruction bytes/references, own-COMDAT local-label
renames, raw frames, non-code storage and public symbols. Only the existing comparator's
own-COMDAT LABEL rule explains local renames; other symbol changes need address/ABI
evidence. Raw section identities are diagnostic, never a frame/data waiver. Prediction
`kind` is `match`, `code_changes` or `code_identical`; its `met` field tests that broad
condition only. The specific predicted instruction/allocation still requires manual
causal review. Compile failures, wrong frontend or unresolved function identities
do not measure a code-change prediction. A successful command means the report was
written, not that a hypothesis passed, a function recovered or an exception approved.

Candidate owner diagnostics include emitted `$T` numeric bindings. For each decoded
absolute memory load, the review compares the referenced bytes at the relocation
addend with the mapped original cell. It compares the original operand when the
complete code layout agrees outside relocations. Unsupported consumers and incomplete coverage up to the next
storage symbol or section end remain unverified. Contradictions report owner, symbol, mapped address and
consumer RVAs before qualification. Review the original evidence to correct a binding.

Summaries group valid experiments' owner regressions by RVA and affected smaller
roots. They are evidence indexes, not another queue or proof of a common cause.
Invalid setup remains visible but contributes no shared-blocker claim. Resolve a
blocker only with fresh complete-owner evidence covering all affected roots. Failed
trials remain unfinished; an unchanged result closes only the tested hypothesis.
Audit generator inputs/outputs and exact commands before drawing a compiler conclusion.

Before full qualification, challenge any promising candidate against complete original
extents, original bugs/read order, types/ABI, source form, all sibling instructions,
data/publics/frames and layout. Preserve reference assembly until every normal gate
passes. Reports distinguish accepted C/C++ bytes, new relocation matches, resolved
blockers and unaccepted candidates. Map each remaining completion requirement to
its current evidence: source/range coverage, runtime provenance, full linked image,
two independent clean original-identical builds and native smoke checks. Neither
this diagnostic nor a successful link advances Phase B or certifies completion.

### Complete comparison scope

The first pass reviews 588 reconstructed functions in 27 production files. It does
not assume that the 1,080 candidates cover every routine in the executable.
Source reports distinguish unreviewed, blocked, different and relocation_match.
Compiler-provided runtime routines are excluded from the active function queue,
dashboards and reconstruction totals; their original symbol/range metadata stays
available for authenticated callee references and historical evidence. An object
match is never labeled exact_function or exact_image. Existing EXACT annotations
and legacy raw-prefix results do not establish instruction equality.

Functions must occupy an isolated /Gy COFF code COMDAT with an unambiguous symbol.
The entire section must have the original extent length; no padding is silently
trimmed. DIR32/REL32 operands are resolved with verified original symbol addresses
and their actual addends. Unknown symbols, unsupported relocations, shared/nonisolated
COMDATs are explicit blockers. Discontiguous ranges require an explicit
`object_regions` mapping in matching.json: a hexadecimal RVA key maps to an ordered
list of complete COMDAT symbol names, one per authenticated original code range.
Missing mappings block comparison; gaps are excluded and no region is truncated.

COFF section records retain their complete logical `size` separately from stored
`data`. Uninitialized-only sections have no file payload; consumers must bind the
logical extent rather than read file-header bytes or synthesize instruction bytes.
Code/initialized-data flags combined with uninitialized data, BSS payloads or
relocations, and file payloads overlapping headers fail closed. Initialized code
COMDATs still compare all stored bytes and references without trimming. This
reader support does not reconstruct final section placement or certify zero-fill
layout in a linked image.

For an isolated complete code COMDAT whose extent length agrees with its mapped
original region, referenced COFF LABEL-class definitions inside that same section
resolve to region VA plus their actual section offset. This follows source-link
placement for compiler-generated switches and preserves relocation addends. Labels
are local to the comparison: they do not enter the global symbol namespace.
Foreign/undefined targets still require evidence-backed correspondences. Ambiguous,
out-of-bounds or conflicting label definitions fail closed; an extent mismatch
cannot use label placement to truncate, pad or rearrange the function. Every byte,
including compiler-generated switch tables, remains in the comparison.

Unsourced CRT inventory names beginning with an underscore may already carry
COFF decoration. They receive no automatic extra-underscore alias: an explicit
evidence-backed `global_symbols` entry must distinguish APIs such as normal
`exit` and quick `_exit`. Source definitions retain their actual C-name decoration.

`decomp/matching.json` records experimental flags and evidence-backed global address
correspondences. The profile is unqualified until representative compiler/CRT
experiments establish broader confidence. Matching byte evidence remains useful
without claiming the compiler's exact historical identity.

Build manifests bind production sources/headers, tooling, policy and the compiler
lock. Unique build directories retain objects, compile logs and comparison reports.
SQLite stores genuine reports; changed inputs, ranges or missing artifacts make them
stale. Exports count shared code ranges once and separate game and library matches.

## Remaining campaign

### Phase A: functions, smallest to largest

The next milestone is the first accepted assembly-free C/C++ relocation-aware
match from the 70 functions recorded as `different` at commit `d25c1c7b`
(733 matches). That commit's `docs/tracking/windows_inventory.json` identifies
the eligible RVAs. Use the current artifact-backed selection view:

```sh
uv run python tools/workflow.py targets --nonmatching-only --json
```

Add `--limit 0` to see the whole subset. Check baseline membership by RVA and
confirm the current comparison is fresh. The filtered view can also surface
unreviewed functions when proofs go stale. Sort by the sum of complete original
code ranges, then RVA. Authenticate unknown extents before ranking them.

State what remains unknown about the selected function. When a path's behavior
is uncertain, trace it in the authenticated Windows instructions, the source,
and the emitted instructions from the complete production owner. Record the
entry conditions and live values, branch conditions, calls and arguments,
ordered reads and writes, and where the path rejoins or returns. Bind the
relevant RVAs, source snapshot, and build evidence in the existing experiment
record. State which effects agree, where they first diverge, and any unresolved
assumptions. A demonstrated difference in behavior gives a source correction
to test. When the relevant effects already agree, use the remaining instruction
difference to predict a specific compiler result. Reuse existing path evidence
when it answers the question. Path agreement earns zero matching credit.

For the smallest eligible function, identify the first unexplained mismatch and an
observation that would distinguish the hypothesis from earlier failed trials.
Read the retained evidence, changed inputs and revisit trigger before carrying
a blocker forward. Verify evidence warnings and unknown baselines. If a concrete
dependency, owner regression or blocker prevents progress, record affected RVAs,
reason, evidence and trigger in the existing experiment records, then take the
next independent smallest differing target. Work on tooling or an already-matching
function only to resolve a named dependency of a selected differing RVA.

Record the target RVA, its baseline `different` state and its newly qualified
`relocation_match` with source form `c`, along with matched bytes, commit and
snapshot. Converting a previously matched assembly body earns source-form credit
only. After the first new match qualifies, resume ascending size/RVA order in the
unfiltered `targets` view, including remaining matched assembly and hybrid bodies.

**Test a hypothesis.** Build the complete affected translation units with pinned
VC4.2. Compare the target with its frozen parent and separately check the
protected production siblings. Record the specific prediction and verdict. End
a failed trial here. For example, moving the unchanged track asset loader at
`0x18DD0` reproduced all 1,174 candidate bytes and regressed four protected
functions. That result was sufficient to reject the move.

**Integrate an exact candidate.** When a production-differing root reaches
`relocation_match` with source form `c`, freeze its tree, manifest and review.
The experiment build and summary publish a hash-bound review locator under
`build/integration/`. For a pre-existing experiment review, run
`experiment-summary` with that review and a fresh output path to publish it.
The shared targets and planning view shows **function matched; integration pending**
on the production RVA. It lists the exact parent ref and manifest, protected
regressions with reasons, and numeric binding conflicts. Independently qualify
even candidates with zero recorded regressions.

Continue on that RVA. Inspect callers, all consumers of the moved or retyped data,
and the source and destination owners. Predeclare a specific integration hypothesis
and retain the applicable ownership moves relative to production in the spec.
Planning defaults to the displayed exact parent with the widest protected
coverage, then the fewest regressions and numeric conflicts. Select a different
retained exact parent explicitly when the evidence warrants it. When expanding
owner scope, build the needed complete owners from the same frozen parent and
supply that manifest with its exact source ref. Compare the trial's root to
the original and each protected function to production. A later partial or
failed experiment leaves the earlier exact candidate available. Before moving
to another target, record the attempted fixes, affected RVAs, independent
evidence and a concrete revisit trigger in the existing blocker record.
Production acceptance and its counts follow the gates below.

**Accept a function.** Verify every instruction byte across the authenticated
extent and resolve every call and data reference to its evidenced target. Freeze
the candidate, run completion and full preservation, calibration, required tests,
audits and exports. Run the existing pinned production-link checks once for
those inputs, then use the fresh actual-index commit hook. A link failure, lost
function, incorrect binding or regression in a protected source form, data,
frame or layout assertion blocks acceptance. Requalify any corrected candidate.
Retain matching assembly and hybrid bodies until their replacements qualify.

Record an accepted function even while unrelated image differences remain.
The isolated November `Race_LoadMeshFiles` replay illustrates the function
criterion: the complete 320-byte C loader matched after relocation, all 732
parent matches held, and the non-empty candidate passed the staged hook.
It is already included in the 733-match baseline. The next milestone raises
that total to at least 734 and the assembly-free C/C++ count from 358 to at
least 359 through a newly qualified baseline-differing RVA.

### Phase B: the complete executable

After game functions have qualified C/C++ matches or positively evidenced, reviewed
assembly exceptions, and all original code regions are accounted for, recover final
absolute placement, translation-unit/link order, section geometry/alignment and
remaining PE/non-code metadata. Do not spend Phase A optimizing whole-image byte
offsets. Existing link/layout regression checks still run in Phase A, and data or ABI
evidence required by a selected function remains necessary. The target view alone
cannot certify complete code coverage or grant assembly exceptions.

The current default-library production link is a diagnostic; original layout, clean
reproducibility and native release certification remain required. Investigate
STACK/code sections rather than assuming their contents are ordinary compiler output.
See [community workflow findings](c_first_matching.md#community-workflow-findings)
for the evidence and limits behind this scheduling choice.

`verify_matching.py --image path/to/IGN_WIN.EXE` reports the whole-file mismatch
count and first differing file offset. For readable PE section tables it also
reports changed COFF, optional-header, and data-directory field values with
their file offsets. The report also shows each section's original and rebuilt
geometry, raw-byte mismatch count, and first differing offset within the section. Sections are paired by name so
the raw comparison remains meaningful when their file offsets move. Whole-file
equality still requires every byte, including headers and overlays, to agree.
Final release verification must additionally
prove source-to-image provenance, prohibit copied-code patches and stubs, rebuild
in two clean directories, and record startup/menu/input/audio/race/shutdown checks.

## File, sound and CD initialized data

The file/sound/CD data producer at `decomp/metadata/file_sound_storage.c`
reconstructs the writable 200-byte interval at VA `0x4BA788`. Completion and
the staged gate compile the complete producer and authenticate its three
code-free contributions, public offsets, values and alignment. Production
LINK supplies the two intervening zero bytes and verifies the entire linked
span, all 28 native data operands and each field's owner. Both original
unreferenced sound-version strings remain present. The adopted producer and
its checks cannot disappear from the index while leaving external views.
This preserves one relative data layout; original absolute placement and
literal executable equality remain unfinished. See the
[version and sound-state evidence](ghidra/windows_cd_state_initialization_matching.md).

## Cleanup

The project storage ceiling is 300 GB decimal (300,000,000,000 bytes), including
all checkouts, Git objects, runtime/toolchains and retained evidence. Also count
launcher scratch outside the folder; moving evidence does not create budget.
`tools/workspace_storage.py` measures `du` allocated bytes. The workspace launcher
checks before, every ten seconds while a command runs, and after cleanup; it refuses
or terminates commands at 295 GB, reserving 5 GB. Measurement failures fail closed.
Existing scratch cleanup remains command-lifetime only; retained proof is untouched.
Periodic checks cannot enforce an instantaneous kernel quota or constrain other
writers. This workspace is an ordinary directory in Btrfs, not a subvolume, and
administrator quota access is unavailable. A true OS hard quota remains unconfigured;
it requires separately validated subvolume/quota administration. Check storage before
other large writes. Do not silently repack, compress or remove historical evidence.

Stage explicit necessary source, tools, tests, docs and required tracking exports.
Keep `database/decomp.db` tracked and `dump.sql` ignored/on-demand. Build trees,
logs, binaries, toolchain copies and duplicate source archives stay out of Git.
Reachable candidate trees and required report-referenced files remain retained.
Review staged paths and size before committing; no history rewrite or speculative
cleanup is authorized by the storage ceiling.

`docs/matching_cleanup.json` lists retired tracked files. The C11/SDL2 source port,
port build/tests, DOS-only scripts and per-function behavioral validation machinery
are removed. Binary/asset inspectors and their tests remain. Original assets,
Ghidra projects, sibling checkout and generated historical proof artifacts are
preserved. The old workflow can be inspected through the baseline Git tag.

## Non-code import recipe

`decomp/imports.json` records the original eight DLL descriptors and 114 imports,
including two unnamed ordinals. `uv run python tools/windows_imports.py` authenticates
that metadata, renders the entire non-executable `.idata` section from semantic
fields and zero padding, and checks configured IAT-pointer correspondences.
Use `--write` to regenerate the recipe from the authenticated target. The Python
`render(recipe)` function also produces the section bytes from JSON alone.
Completion and staged gates require this check; the recipe participates in input
hashes. This is one reconstructed metadata component, not a whole-file equality,
complete production link or release certification. Code thunks and IAT pointer
slots remain distinct. Ordinal imports are not assigned guessed names.

## DirectPlay ordinal import library

`uv run python tools/build_directplay_imports.py` builds the missing DPLAYX.LIB
with the pinned librarian into a new `build/directplay-imports/` directory. It
checks the authenticated original caller/thunk/IAT chain for ordinals1 and2,
retains DPLAYX.dll identity and NONAME lookups, and validates the generated
archive. COFF source labels describe argument cleanup; they do not infer DLL
export names. The manifest binds all current reconstruction inputs, librarian
hash, definition text and output library hash.

Use this generated library with the other correct SDK libraries for production
link diagnostics. DPLAY.LIB imports a different DLL and is not a replacement.
Native import/API validation is not execution of the complete network module
or certification of image layout.

## DirectInput named import library

`uv run python tools/build_directinput_imports.py` generates DINPUT.LIB in a new
`build/directinput-imports/` directory using the pinned librarian. The original
caller/thunk/IAT chain authenticates the named DirectInputCreateA lookup and
four-argument WINAPI interface. A metadata-only COFF source-label binding adds
@16 without changing the DLL lookup or any runtime section bytes. The librarian
rebuilds indexes; fixed-size archive member identities retain the seed DLL name
without changing member/index payloads or offsets. Strict checks and the manifest
bind those operations to the original metadata and current sources.

Use the generated DINPUT and DPLAYX libraries with the six correct SDK import
libraries for production link diagnostics. Their availability does not resolve
missing game/CRT definitions or establish original executable layout/equality.
The native DINPUT check creates and releases a real version300 interface; it
does not execute production keyboard initialization or device polling.

## Compiler-owned runtime metadata

Extended decimal factors, CRT startup/SEH scope and FS-relative symbols are
supplied by the pinned default runtime libraries. The manual producers and their
source-only completion checks are retired. Authenticated original data/range
metadata remains evidence, and code-free ABI assertions still compile. Game
comparison and complete linked-library checks remain mandatory.


## Default-library production-link diagnostic

After workflow completion, build fresh DirectPlay and DirectInput support, then run:

```sh
uv run python tools/link_production.py --manifest BUILD_JSON --directplay DPLAY_JSON --directinput DINPUT_JSON --zero-fill ZERO_JSON --renderer-state RENDERER_JSON --cdp-dispatch CDP_JSON
```

The diagnostic validates all complete game owners, metadata/support hashes and the
compiler lock, then uses pinned LINK with the original DLL libraries and enabled
hash-locked LIBC/OLDNAMES. CRT startup/SEH/numeric support requires no manual producer
or command-line support manifest. No CRT source object or archive checkpoint is
prepared and discarded. Linked-game bodies/operands, frames, data, imports,
resources and library ownership/layout audits remain mandatory. A successful link
is linked_vendor_unverified; original layout, native acceptance and exact executable
equality remain unfinished.

## Shared data zero region

`tools/windows_zero_fill.py --manifest BUILD_JSON` compiles the complete numeric
C data producer at decomp/metadata/windows_zero_fill.c with the pinned compiler,
authenticates its entire initializer, and renders only non-code COFF labels and
zero storage. decomp/zero_fill.json binds the original writable PE data header,
1634688 virtual zero bytes, the160-byte file-backed zero prefix needed by the
crossing palette view, and all evidenced typed data labels. Individual game
buffer ends remain unknown; no capacities or checks are introduced.

The source bundle retains actual compiler commands, object/log/input hashes and
the full source manifest. The rendered object has two adjacent32-byte-aligned
.data contributions: initialized numeric zeros, then uninitialized zero-fill.
The latter is named .ignz and requires /MERGE:.ignz=.data with pinned LINK4.2;
its ordinary uninitialized .data subsection would become a separate output section.
All labels are section-relative. The original code and comparator remain intact.
Existing source definitions become exact typed extern declarations; the recipe
rejects duplicate storage, conflicting addresses, initializer pointers, code,
foreign labels or stale source/consumer manifests. The square-table private name
becomes an external source name at its authenticated center-minus1200 placement.

Full completion and the actual-index gate compile every complete code owner,
compile the complete data producer separately, validate the backing recipe and
retain its actual artifacts in matching_runs. No synthetic function row is added.
An adopted component cannot be deleted from the index while leaving its views.

Pass the fresh zero-fill support manifest to link_production.py with --zero-fill.
It validates the source initializer, labels and all complete consumer objects,
then links only the rendered non-code object alongside real game code and import
objects. The data proof object is not linked twice. This restores shared relative
state/overflow relationships inside the region; final absolute placement, all
other non-code bytes, complete linking and native game acceptance remain open.
The component is not exact executable certification.

The version 2 zero-region recipe assigns the final 4,384 bytes to the nine
real COMMON allocations supplied directly by pinned LIBC. The game backing
ends at the one-past font address and supplies 1,630,464 bytes, including the
160-byte file-backed prefix. The complete numeric source initializer still
authenticates all 1,634,848 original bytes and every typed game label.
The existing LINK order file names the real COMMONs in authenticated order;
no replacement runtime object or artificial padding is linked.

Production validates all nine COMMON owners/offsets, 99 runtime operands,
three font bounds and the complete joint zero domain. Completion requires
the adopted version 2 recipe; staged review rejects its downgrade or the
loss of its backing/checker inputs. This restores relative ownership and
adjacency. Absolute section placement, raw-file rounding and literal
executable equality remain unfinished. See the
[runtime boundary evidence](ghidra/windows_manual_crt_retirement.md#default-library-common-allocation-order).

## Scene initialized storage

`tools/scene_flare_storage.py --manifest BUILD_JSON` regenerates the84-byte
numeric flare-prefix/projection-scale/path-interval span at498448. Completion
and the actual-index gate require four canonical symbols in the complete race
translation unit to retain one writable initialized contribution, exact offsets
and all numeric bytes, with no pointer relocations or duplicate owners. Original
bytes, address evidence, current complete owners, inputs, compiler lock and
object hashes are checked. This preserves the original overlap with live fields;
it is not a guessed mesh allocation bound or original executable placement.

## Shared initialized style/score span

`tools/ghost_scores_storage.py --manifest BUILD_JSON` checks the complete64-byte
writable numeric span at492A08 from its semantic four doubles and eight integer
scores. Style3's high word at offset28 is rank0 of the existing nine-word score
view. One packed ordinary C definition in the ghost-save owner preserves this
overlap; separate prefix/array definitions introduced a measured alignment gap
and are rejected. No instruction bytes or runtime alias functions are emitted.

Full completion and the actual-index gate authenticate original bytes, current
complete owners, compiler lock, object hashes, storage flags, absence of pointer
relocations/duplicate backing and all15 native DIR32 consumer references/addends.
The old ghost/results functions use canonical span+28 and retain their full
relocation-aware matches. The source-level old array name is a macro address
view, without separate storage. Once adopted, the component cannot disappear
from the index. This is a numeric data-layout proof, not final absolute placement,
a complete production link, native game acceptance or exact executable equality.


## Complete-function retention after production linking

Production diagnostics explicitly pass /OPT:NOREF and require every complete
compiled function in the pinned linker map. tools/linked_code.py validates actual
object ownership, full file-backed nonoverlapping extents and independently bound
linked bytes/relocation addends. Initially unanchored private operands remain
blocked until tools/linked_private.py can prove source-scoped immutable numeric
contributions from a controlled pinned-LINK COFF debug companion. It requires
complete program congruence under measured readonly metadata displacement and
HIGHLOW adjustment, independent public anchors, and strict whole-code checks of
both images. Unsupported layouts or bindings fail closed; no addresses are
inferred from instruction operands. See [the private binding evidence](ghidra/windows_link_private_bindings.md). The exact authenticated import lookup multiset must also agree.
Image/map/detailed-report hashes are recorded. These checks do not change original
function comparison states or certify original image layout/equality. See
[the retention evidence](ghidra/windows_link_retention.md).

## Renderer initialized state

`tools/renderer_state.py --manifest BUILD_JSON` compiles three complete numeric
data producers with the pinned compiler. The renderer block has 432 initialized
bytes at VA `0x4bad60`. The LISA raster block has 204 initialized bytes at
`0x4ba580`. The shaded triangle block has 9,764 initialized bytes at
`0x4b3ce8`. Their recipes record typed declarations, view sizes and instruction
operands. Each operand must decode inside its owning module.

Workflow completion and the staged gate verify the source initializers,
their compiled view-size assertions, and all code owners that consume the
data. The gate rejects duplicate backing, overlapping authenticated spans,
changed payloads and stale inputs. Each region contributes a code-free COFF
object with section-relative labels. Supply the resulting manifest to the
production linker with `--renderer-state`. The linker checks the complete
file-backed ranges and the relative addresses of their labels in the final PE.
See [renderer evidence](ghidra/windows_renderer_initialized_state.md) and
[LISA raster evidence](ghidra/windows_lisa_edge_geometry.md).

The renderer-state bundle additionally requires six complete native input,
perspective and transformed-sprite producers:462 initialized bytes and31 typed
views. Schema7 retains all six earlier regions. Only the extent-pinned308-byte
perspective view has nonzero words:12582912,15 and16; every other byte remains
checked against its semantic C initializer and the authenticated original.
Completion and the actual-index gate reject duplicate COMMON/source backing,
missing components, stale inputs or changed values, including unreferenced cells.
Production linking verifies file backing, writable permissions, every label and
the10082-byte contiguous flat-tail/shaded/perspective data relationship. No code bytes or
padding instructions are installed. Original absolute placement and executable
equality remain unfinished. See [native scratch storage](ghidra/windows_native_scratch_storage.md).

## Writable font state

`tools/font_state_storage.py --manifest BUILD_JSON` authenticates the complete
20-byte span at4BA6C4 from its initialized int,11-byte context text, one zero
alignment byte and four-byte signature. One ordinary writable C span and a checked
private layout view in the complete font owner preserve fields at0/4/15/16. Typed legacy views add
no storage. Backward CMPSB observes the context/padding before the signature.

Completion and the actual-index gate require fresh complete owners, pinned hashes,
the entire compiled initializer and seven exact native DIR32 addends. Duplicate
backing, readonly/code/BSS data, pointer initializers, foreign fields, stale manifests
and differing complete consumers fail closed. Once adopted, the component cannot
disappear from the index while leaving views. This restores relative data behavior;
final absolute placement and exact executable equality remain unverified. See
[the font state evidence](ghidra/windows_font_initialized_state.md).

## Writable surface state

`tools/surface_state_storage.py --manifest BUILD_JSON` authenticates the complete
88-byte writable span at4BAC8C: null clipper pointer, desktop depth8, two adjacent
NUL-terminated messages at offsets8/40, and two trailing alignment zeros. One
ordinary C aggregate in the complete surface owner retains volatile pointer/int
and const text views with checked offsets/sizes and no separate legacy backing.

Completion and the actual-index gate check fresh complete owners and pinned
inputs, all compiled initialized bytes, storage flags, absence of pointer
relocations/foreign or duplicate backing, all11 exact native field references,
and full rebuild/shutdown matches. Constructor remains different. The adopted
component cannot disappear from the index. This restores relative writable
storage; original absolute layout and exact executable equality remain unfinished.
See [the surface state evidence](ghidra/windows_surface_initialized_state.md).

## Authenticated complete-source code order

`decomp/code_order.json` lists the complete source COMDATs in authenticated original
region order. `tools/code_order.py --manifest BUILD_JSON` verifies target/routine
fingerprints, explicit/default region mappings and complete current compiled-owner
coverage. Completion and the actual-index gate require this check. Partial adoption,
missing/extra/ambiguous code, stale inputs or removal of the adopted policy fail closed.

Production linking generates and hashes a fresh order file and passes it to pinned
LINK4.20 using its evidenced C-name dialect. Every requested name and map position
must agree; ignored names fail validation. Complete-function, private-data, import,
source/data and HEAD regression checks remain mandatory. This restores source-code
order and measured contiguous group layouts without assigning original addresses,
changing extents or rewriting instructions. Different functions, other section/data
placement, two clean identical builds, native game acceptance and exact executable
equality remain unfinished. See [the ordering evidence](ghidra/windows_code_order_linking.md).

The LISA `.text` placement recipe checks six complete matching groups: the
33-entry scene/texture group, four packet/raster groups containing another
18 entries, and the adjacent gradient/sorter pair. Link-only COFF alignment flags
make pinned LINK generate the original 367 INT3 gap bytes across all 53 entries.
Every whole body and all 30,130 relative
layout bytes remain checked; group anchors do not assign original absolute RVAs.
See [the entry-alignment evidence](ghidra/windows_lisa_entry_alignment.md).

The writable `code` section uses dense entries and 16-byte entry boundaries.
Completion and the staged gate derive these boundaries from the authenticated
complete extents and check the corresponding compiler COMDATs. The pinned
compiler assembles the padding instructions and compiles the three initialized
boundary zeros from `decomp/metadata/raster_padding.c`. The link recipe places
those bytes between dense copies of the LISA and renderer COMDATs, using the
existing writable section marker object to carry all 21 gaps. The linked map
and retained bodies must agree at all 26 original section-relative offsets and
preserve the section's virtual and raw sizes. The production gate also checks all
150 gap bytes and the 105-byte raw alignment tail. See
[the raster placement evidence](ghidra/windows_lisa_edge_geometry.md).

The LISA perspective-gradient initializer uses a handwritten 48-byte frame.
The completion, actual-index and production code-order checks bind its complete
matching body to the authenticated FPO fields. Production supplies those fields
in the existing linker input row and verifies the PE debug overlay against the
actual link copies. See [the gradient evidence](ghidra/windows_lisa_vc42_gradients.md).

The perspective sorter at RVA512E0 uses an eight-byte frame and one cdecl pointer
argument. Completion and both link paths require its complete 388-byte match,
instruction-derived 14-byte prologue, interleaved restores/publications and native
FPO fields. Only the checked compiler debug placeholder changes on a link-only
copy. Its existing typed packet/work views and zero-middle-index bug remain intact.
See [the sorter evidence](ghidra/windows_lisa_perspective_sort.md).

The adaptive LISA polygon emitters use handwritten 52-byte frames.
The same code-order and overlay checks cover both frame contributions, and
also authenticate the shared immutable depth-blend coefficient. See
[the emitter evidence](ghidra/windows_lisa_adaptive_perspective_emitter.md).

The LISA billboard emitters at RVAs4D0F0/4D230 reserve one DWORD and save four
registers. The scene-packet frame checker requires both complete matching bodies,
derives their 13-byte prologues and exact epilogues, and checks both native FPO
records alongside the five earlier line/point handlers. Only verified compiler
debug placeholders change on link-only object copies; both actual linked entries
and the entire debug overlay remain checked. See
[the billboard frame evidence](ghidra/windows_lisa_billboard.md).

The platform host-event handler uses a 100-byte message frame and saves EBX
and EBP. Code-order validation authenticates the entire body and its FPO row.
The linker binds the recovered fields in a copy of the platform object. See
[the host-event evidence](ghidra/windows_game_network_events.md).

## Stage 3 resource-loader frame and format owner

The complete386-byte Stage3 initializer at RVA18C40 uses its documented native
schedule after complete-owner C and mixed-assembly controls failed to retain the
register/read order or native ESP frame. Its checked52-byte path, saved EDI and
four-byte prologue bind the original FPO row. Completion and staged code-order
checks require the whole matching body and the existing writable16-byte SRF
format in race_scene_init.c, with no duplicate pooled storage or pointer fixups.
Production binds only the qualified compiler debug placeholder on a link-only
race object copy and checks the actual format owner/bytes/permissions alongside
all previous game frame and layout assertions. No original code payload is patched.
The native unchecked path, wrapping accounting, returning-fatal continuation and
inherited-DF clear remain intact. This is function/relative-data evidence, not
original executable equality or native game acceptance. See
[the Stage3 reconstruction](ghidra/windows_race_load_stage3.md).

## Vendor-owned CRT floating-point state

The unused manual72-byte numeric producer is retired with its CRT consumers.
Default runtime libraries own their numeric storage. Game numeric and shared
backing producers retain their complete extents, layout assertions and mandatory
source/linked checks. No game data or instruction payload is patched.

## Writable CDP dispatch/state span

`tools/cdp_dispatch.py --manifest BUILD_JSON` authenticates the complete217-byte
register-call decoder at499ABC,the48-byte real wrapper,and the1028-byte writable
span at499B95:256 semantic code pointers followed by a null saved-stream slot.
The complete data producer generates ordinary C DIR32 initializers whose addends
name authenticated handler starts inside the fully matching decoder. Neither
original instruction bytes nor original table bytes are copied into producers.
The code-free complete producer decomp/metadata/cdp_dispatch.c uses an explicit
code-address view; the pinned compiler loses addends on function-pointer casts.

Completion and the actual-index gate validate every complete current owner,
all256 pointer fields/relocations,the +1024 state placement,unchanged typed views,
original instructions and requalified private numeric identities. Missing or
foreign backing,changed fields,stale builds and differing complete consumers fail
closed. An adopted check cannot disappear from the index. No function row is
created for metadata. Production linking checks the complete linked writable span,
all256 HIGHLOW fixups and both real code consumers from independent public/map
anchors. Pass the fresh bundle with --cdp-dispatch to link_production.py. The data producer
object is linked once;owner/producer/metadata-object counts are120/4/5. Original odd placement,code-to-table adjacency and the original
non-executable writable decoder-code section remain layout work. It is not native
game acceptance or exact executable certification. See
[the decoder evidence](ghidra/windows_menu_cdp_decoder_matching.md).

## Readonly menu debug numeric span

`tools/menu_debug_numeric.py --manifest BUILD_JSON` authenticates the32-byte
readonly span479760 from ordinary C values1/16,100,160,1/2 in the complete menu
owner. Its100 cell is distinct from the lap formatter's cell479280. Checked
numeric/frame/stat views retain the exact four offsets without allocation guesses.

Completion and actual-index gates require fresh complete owners and pinned hashes,
all32 initialized bytes,readonly non-code storage,no pointer/foreign/duplicate
backing,nine native DIR32 addends,and complete original matches for the three debug
parents and real one-byte retail point callee. Missing or stale adopted support
fails closed. No extra runtime helper or metadata object is linked; the ordinary
C aggregate is linked once with its owner. This restores one relative numeric span
and complete function schedules; original absolute layout,full game execution and
exact executable equality remain unfinished. See
[the debug evidence](ghidra/windows_menu_debug_schedule.md).

## Readonly LISA calibration and camera numeric definitions

`tools/lisa_camera_numeric.py --manifest BUILD_JSON` authenticates one96-byte
readonly calibration span at47ADC0 from ordinary C fields: two engine doubles,
seven viewport doubles, half as binary32, mipmap one128th as binary64 and two as
binary32. Checked natural alignment retains zero gaps at76 and92. Existing camera
and mipmap names are member views without separate storage. The shared angle scale and
four adjacent transform scales cover a 40-byte read-only span at 0x47AE68.
The two other matrix doubles retain their separate bindings at 0x47AE90
and 0x47AE98.

Completion and actual-index gates require fresh complete owners,pinned hashes,
152 authenticated numeric bytes, read-only backing, no duplicate or pointer
storage and 48 verified numeric references. The original engine, viewport,
visibility matrix and mipmap checks cover their complete bodies. The gate
also covers both complete camera-transform consumers. The mipmap body now passes the unchanged
whole-function comparator; its filter and expansion dependencies remain different.
The adopted recipe and all previous camera constraints
remain mandatory. These checks establish numeric identities and relative layout,
not original absolute placement,native game acceptance or executable equality.
See [the engine evidence](ghidra/windows_lisa_engine_allocation_schedule.md) and
[the camera evidence](ghidra/windows_lisa_camera_schedule.md).

Complete mipmap frame and original-call evidence: [mipmap schedule](ghidra/windows_lisa_mipmap_schedule.md).

## Writable LISA lookup path span

`tools/lisa_lookup_storage.py --manifest BUILD_JSON` authenticates the complete
32-byte writable path span49C9C4 from ordinary C strings and original zero alignment.
Write mode,extension,suffix,directory retain offsets0/4/12/20. The gate requires
all fresh complete owners,pinned inputs,one writable non-code initializer,no pointer
relocations/foreign or duplicate backing,seven exact native references and complete567/84/62/206-byte lookup/file/log
consumer matches. Completion and the actual-index gate
retain this adopted check alongside every earlier storage/layout assertion.
The shared typed field removes pooled write-mode COMDATs from file/log; the gate
rejects duplicate pooled mode storage in every complete owner. This proves
relative string storage and instruction correspondence; original
absolute placement,complete game acceptance and executable equality remain open.
See [the lookup schedule](ghidra/windows_lisa_lookup_schedule.md).

## Vendor-owned inverse-trig entries

The default runtime libraries supply inverse-trig and other CRT math entries.
Their authenticated original names/ranges remain external callee evidence; the
manual native entry/descriptor producer and its preservation-link paths are
retired. Game source and callee correspondence checks remain strict.

## Writable menu scene paths

`tools/menu_scene_paths.py --manifest BUILD_JSON` authenticates the complete134-byte
writable span at49211C from five ordinary C text fields and seven inter-string zero
bytes in the complete menu owner. `decomp/include/menu_scene_paths.h` names offsets
0/28/56/84/108;the complete owner compiles its size/offset checks. These are static
image widths,not inferred heap capacities. No new producer or metadata object is
linked;the ordinary C aggregate is linked once with its owner.

Completion and actual-index gates require all fresh complete owners,pinned hashes,
one writable non-code initializer,no pointer/foreign/duplicate backing,all ten
DIR32 field references and the complete760-byte scene match. They reject all five
retired pooled path definitions and stale or partial manifests. Once adopted,the
component,owner and header cannot disappear from the index. Existing comparison,
metadata and layout checks remain mandatory. This proves one relative text span
and the complete initializer schedule,not original absolute layout or executable
equality. See [the scene evidence](ghidra/windows_menu_scene_initializer_schedule.md).

## Original Windows resources

Completion and the staged rebuild run the pinned CVTRES on the ten numeric
bitmap, icon, group-icon and multilingual dialog resources. Both compare the
complete generated resource contribution against all 28,160 original
file-backed bytes. Production linking builds a fresh resource object and
validates the entire linked section at its actual RVA. The link report records
the section hash, original and linked placement, and the ten RVA fields.
Original absolute placement and whole-image equality remain open. See
[the resource evidence](ghidra/windows_native_resources.md).

## File-backed STACK section

The PE metadata owner in `decomp/metadata/windows_stack.c` declares 512 zero
bytes in the named writable initialized section. The original section starts at
RVA 0x24D000, has flags 0xC0000040 and contains no base relocations. No original
HIGHLOW operand points into its 512-byte extent. Ghidra reports no incoming
references to the start. Its runtime purpose is unknown.

Completion and the staged gate compile the complete owner and check its public
symbol, section flags, contents and relocations. Production linking repeats the
build and verifies the actual PE section, including both file and virtual sizes.
The link report records the resulting RVA. Original absolute placement is open.

## CRT constructor and termination table placement

The eleven original ordered constructor, pre-termination and termination slots
are still checked across the complete44-byte writable prefix and all three
HIGHLOW relocations. The sole game constructor pointer is compiled from
windows_game_initializers.c and verified as code-free metadata. The pinned default
CRT supplies its own boundaries and stream initialization/termination callbacks.
Production verifies every actual slot, callback owner and absence of a separate
.CRT section. The manual CRT table producers are removed.

## LISA state between the lookup and flat line tables

The renderer-state build and staged gate verify the complete 134-byte
writable span between the two table banks. A pinned C producer checks
the six field offsets and the final alignment byte. Production linking
checks the file-backed bytes and every public label against the link map.
The line handlers still require verified code destinations before their
writable dispatch tables can enter the production link.

The same renderer-state checks cover 140 bytes immediately following
the shaded line dispatch bank. The quad producer verifies the relative
positions of the width pair, line steps, working vertices and temporary
triangle packet. Its contribution requires four-byte alignment.

Production LINK receives verified local basenames for all metadata
objects in its response file. The longer metadata paths produced
nonzero reserved MISC bytes with the quad contribution. The production
gate checks these bytes, the private-symbol evidence link and the PDB.
The primary response file also names the generated order list as
`/ORDER:@order.txt` in its own working directory. The separate COFF evidence
link uses the absolute path to the same order list. See
[the order-file spelling trials](ghidra/windows_code_order_linking.md#link-response-file).

The LISA context producer covers the dispatcher publications, viewport,
dimensions, 600 row offsets and 15,002 reciprocals. Its 62,508 writable
bytes end at the original command dispatch table. The linked-state
check verifies all 19 public offsets and the full file-backed span.

## Writable raster command and initializer tables

The command-table producer builds its 23 command pointers and ten initializer
slots as one 132-byte writable aggregate. The staged gate verifies the original
table, both source owners, every command destination, the dispatcher prefix
and the nine nonzero initializer pointers. The production link checks actual
destinations, all 32 HIGHLOW fixups and the null terminator. The adapted command
handlers still require reconstruction. See [the dispatch evidence](ghidra/windows_lisa_threaded_command_tables.md).

The six public renderer span adapters, 20..32 bytes, retain narrow private-register
calls with named stack arguments and compiler-managed saves/returns. Completion,
the actual-index gate and production linking require complete matches and exact
natural native 0x101/0x303 frames; placeholders, overlaps and foreign owners fail.
These are hybrid recoveries. See [the frame evidence](ghidra/windows_renderer_span_c_frames.md).

## Private spatial sound numeric order

`tools/spatial_sound_storage.py --manifest BUILD_JSON` authenticates the 32-byte
readonly span at `0x47A868` from the existing private C doubles zero, distance
scale, radius and attenuation. It separately verifies the eight-byte timer at
`0x47A860`. Completion and the actual-index gate require all fresh complete
owners, pinned hashes, private field definitions, exact numeric layout and all
thirteen original/source qword operand identities. The spatial function remains
different; this guard cannot certify a function match.

Production linking derives the ordinary readonly contribution base from two
independent public race-data map anchors and checks the entire pointer-free
source contribution. No extra runtime object or public private-data alias is
introduced. The timer's adjacency and original absolute placement remain open,
as do the spatial function schedule and executable equality. See
[the storage evidence](ghidra/windows_race_spatial_numeric.md).

## State dispatcher numeric span

`tools/game_state_numeric.py --manifest BUILD_JSON` authenticates 48 readonly
bytes at `0x4797D0`: five semantic doubles and eight opaque zero bytes. Compile-time
layout assertions, all fresh complete owners, exact initialized storage, six
original references and six source operand identities are required by completion
and the actual-index gate. The source schedule remains different and is checked
as such; this recipe cannot certify a function match. Production linking checks
the entire source readonly contribution and all six actual linked operands using
the source-owned public data symbol. See [the evidence](ghidra/windows_game_state_correspondences.md).

## Resolution rain factors and mode paths

`tools/race_resolution_numeric.py --manifest BUILD_JSON` authenticates the
16-byte private rain-factor pair and all six ordered m64 FMUL reads. It also
requires three fresh mode loads and continuation from each of the first two
successful palette paths to the next mode test. Completion and the actual-index
gate bind all complete owners and current hashes. Production linking checks the
entire readonly contribution from two public anchors and all six actual numeric
operands. This narrow proof leaves the differing function and executable
uncertified. See [the schedule evidence](ghidra/windows_race_resolution_schedule.md).

## Frame rotation factors and conversion dependencies

`tools/menu_rotation_numeric.py --manifest BUILD_JSON` authenticates the readonly
16-byte rotation-factor pair at479208 and the separate eight-byte center factor
at479250. Completion and the actual-index gate require all fresh complete owners,
the real matching39-byte conversion helper, all eighteen source m64 FMUL reads,
nine ordered unspilled products and the five documented direct assembly conversions.
The original has ten multiply pairs and fifteen conversion call sites; source
currently has nine and thirteen. No complete function match is certified.

Production checks the complete readonly contribution from independent public
anchors, both numeric definitions and actual linked data/conversion operands.
The adopted check cannot disappear from the index. The pair's relative layout is
recovered; its separation from the center cell, absolute placement, remaining
frame schedule and executable equality remain unfinished. See [the numeric and
compiler evidence](ghidra/windows_menu_rotation_numeric_schedule.md).

## Writable menu caption and editor text

`tools/menu_text_storage.py --manifest BUILD_JSON` authenticates the complete
32-byte writable span at4920EC: the21-byte language caption, three opaque zero
bytes and the eight-byte editor-width text at+24. An ordinary C aggregate retains
the const caption and mutable editor array views, with size/offset assertions.

Completion and the actual-index gate require all fresh complete owners and pinned
hashes, exact initialized writable non-code backing, no pointer fields or duplicate
legacy storage, and all three source field references. Production checks the full
linked span, permissions and actual field operands from the public owner symbol.
The adopted check cannot disappear from the index. Both complete consumers remain
different; absolute placement, full game execution and executable equality remain
unfinished. See [the storage evidence](ghidra/windows_menu_caption_editor_storage.md).

## Text coverage and library metadata

`tools/code_coverage.py` partitions the complete authenticated .text virtual
extent into whole game-source mappings, external library contributions, SDK
thunks, source-built keyboard data and explicit gaps. The eight-byte VC20XC00
marker is library metadata, not reconstructed source. Every boundary, fingerprint,
relocation in gaps and the raw-file zero tail remains checked. The175 renderer
instruction-fragment bytes remain unproduced; the assembler limitation and exact
executable equality remain open. No original instruction producer is added.

## Joystick initialization frame

The complete joystick initializer at RVA0x596A0 uses the documented native
register/x87 schedule in joystick.c. Its symbol-first indexed address form is
required: the pinned assembler drops EDX from the alternative register-first
array expression. Full885-byte relocation-aware comparison catches that wrong
producer. No original instruction payloads, emit directives or padding are used.

`tools/joystick_init_frame.py` requires the complete matching body, derives the
8-byte frame/three saved registers/11-byte prologue from original instructions,
and checks the native FPO row. Code-order completion and staged validation require
this proof. Production linking binds only the checked compiler debug placeholder
on a copy of joystick.obj; the normal linked-code and debug-overlay audits still
check the whole function, actual operands and final FPO placement. This preserves
original API failure, unsigned conversion, live publication and inherited-DF
behavior without certifying connected-device/game acceptance or image equality.

## Authorized vendor runtime ownership

The user's instruction permits pinned default LIBC/OLDNAMES and removes all
archive-backed and redundant manual CRT functions from active reconstruction.
All349 compiler-provided entries retain authenticated names, ABIs, original ranges
and fingerprints with no source assignment. They are excluded from source queues,
dashboards and progress totals. There is no archive extraction/preservation build,
manual CRT comparison/link path or reconstructed-runtime option.

The existing code-free windows_runtime_abi.c compiles retained source/header
layout assertions and is never linked. Actual game callers keep required runtime
declarations. Eighteen unused CRT-only zero-region labels and obsolete manual
metadata/check paths are removed while the complete game backing spans and layout
assertions remain intact. Existing whole library-member audits use external
callee evidence and remain mandatory alongside all game regressions, data/frame,
resource/import and linked-code checks.

Default library directives resolve only to locked basenames with LIB restricted
to the pinned toolchain. Vendor ownership/provenance, source relocation-aware
matches and exact executable equality remain distinct. A successful link is
linked_vendor_unverified; complete original layout and native game acceptance
remain unfinished. See [the retirement evidence](ghidra/windows_manual_crt_retirement.md).

## Changed-car mesh replacement frame

`tools/race_mesh_reset_frame.py` requires the complete403-byte native mesh-change
producer at RVA0x269A0 and authenticates the original one-local/one-argument frame,
four saved registers and24-byte prologue. Its checked borrowed frame emits no
persistent storage. Completion and actual-index code-order validation require the
full comparison and native FPO evidence. Production linking changes only three
FPO debug payload bytes in a copy of the complete owner; the linked game-code and
debug checks verify the entire resulting body, operands and native frame. Original
absolute placement and executable equality remain open. See
[the mesh schedule evidence](ghidra/windows_race_mesh_reset_matching.md).


## Race confirmation dialog frame

The existing `tools/transition_wave_frames.py` registry requires the complete
466-byte confirmation dialog at RVA0x38880, its original one-local/three-save
frame and12-byte prologue. Completion and the actual-index gate enforce that
proof. Production frame binding changes only three FPO debug bytes on a complete
owner copy; linked code/debug checks verify the native body and frame. The linked
relative-layout check retains all fourteen INT3 bytes before sub_00438A60.
The checked borrowed view adds no storage, and the original unset-width path,
inherited-DF clear, live state reads and real rendering calls remain. Original
absolute layout and executable equality are unfinished. See
[the dialog evidence](ghidra/windows_race_confirm_dialog_matching.md).

## Native shaded-triangle row kernel

`tools/lisa_shaded_rows.py` requires the complete485-byte ESI kernel at0x535AB,
its existing state bindings and all five inline bridges in the still-adapted
triangle parent. The bridges preserve C registers without a wrapper function.
Completion and actual-index code-order validation require these checks.

The original frameless register kernel has no FPO row. The pinned LINK control
qualifies LNK_REMOVE for its exact synthetic compiler .debug$F contribution.
Production changes one section-header flag byte on a complete-owner copy; code,
data, symbols, relocations and debug payloads remain intact. Shared FPO audits
accept only authenticated omissions and keep every other record mandatory.
The linked check requires actual FPO absence alongside complete source-body and
state retention. Original absolute layout and executable equality remain open.
See [the kernel evidence](ghidra/windows_lisa_shaded_rows_matching.md).

## Native initializer debug records

`decomp/lisa_initializer_debug.json` and `tools/lisa_initializer_debug.py` bind all
ten complete matching native initializers in lisa3d.c,617 code bytes. The original
has no overlapping FPO records for seven entries. WorkspaceA4FF20/56,
WorkspaceB52010/56 and Dispatch52770/136 have zero-parameter records. The compiler
objects retain all ten raw records. On a complete-owner link copy, production
marks seven section-header LNK_REMOVE flag bytes and corrects three parameter-count
bytes from3 to0, omitting112 linked debug bytes without changing instructions,
data, symbols or relocations.
Full code-order and shared debug audits require the pinned original fingerprints,
existing state bindings, exact placeholders and correct owners. Linked checks
require seven actual FPO absences and three exact native frames alongside complete
source-to-image code retention.
Recipe and evidence freshness and the adopted staged component are mandatory.
Present records cannot be discarded; an unmatched body cannot qualify a debug
binding. This is metadata progress, with no function-match or C/C++ gain. Original
absolute layout and executable equality remain unfinished. See
[the initializer evidence](ghidra/windows_lisa_initializer_debug_absence.md).

## Shadow polygon emitter frame

The existing `tools/lisa_scene_packet_frames.py` registry requires the complete
492-byte shadow emitter at RVA0x4CF00, its three local words, four saved registers,
18-byte prologue and both polygon-consuming exits. Completion and actual-index
code-order gates require this proof alongside every existing scene packet frame.
Production binding changes only qualified FPO debug fields on a complete-owner
copy; linked code/debug checks retain the whole body, all nineteen operands and
native frame. Existing caller/dispatch slots and storage remain. Original absolute
layout, native game acceptance and executable equality remain unfinished. See
[the shadow evidence](ghidra/windows_lisa_shadow_emitter_matching.md).

## Indexed triangle emitters and extended entry groups

The mandatory scene packet frame registry includes the513/527-byte emitters at
RVAs0x4B770/4B980, their five local words, four saves,7-byte prologues and both
polygon-consuming exits. Production binds only qualified FPO fields and verifies
actual retained code, operands and frames. Complete source comparisons remain strict.

The existing LISA alignment recipe now requires56 entries and400 INT3 gap bytes,
extending4B5E0..4B980 and4CF00..4F070. Complete matching bodies qualify only COFF
alignment flags; pinned LINK generates padding and the linked check verifies every
actual entry and gap. No instruction or padding payload is copied from the target.
Original absolute placement, native game acceptance and executable equality remain
open. See [the indexed emitter evidence](ghidra/windows_lisa_indexed_emitters_matching.md).

## Native polygon batches and shared depth emitter

The scene packet registry requires complete815/1160/989-byte producers at
RVAs0x4C2E0/4C610/4CB20, their four/six/nine local words, four saves,25/25/14-byte
prologues,0/0/2 argument words and both exits. Live batch count compensation and
canonical cache/count identities are mandatory. Production binds only qualified
FPO debug fields; all linked code, operands and frames remain audited.

The LISA alignment recipe now joins the18-entry span4C2E0..4F070 and checks59 entries
and427 INT3 bytes overall. Complete native bodies qualify only alignment flags;
pinned LINK generates the gaps and linked verification checks every actual entry
and relative displacement. Original absolute layout and executable equality remain
open. See [the native batch evidence](ghidra/windows_lisa_batch_native_matching.md).

## Native race setup, weather and torque owners

`tools/race_setup_frames.py` requires the five complete native producers at
1FE60/196A0/34580/1CEA0/11DC0, their decoded entries/every exit and original FPO rows.
Completion and actual-index gates verify full bodies and the sole writable84-byte
weather error-text contribution, including three pointer addends and absence of
retired/foreign/duplicate backing across every complete owner. Production binds only
qualified FPO debug fields and checks actual retained code, frames, text permissions,
bytes and pointer-free storage. All existing checks remain mandatory.

The default runtime libraries remain pinned; these are game-source producers with
real allocator/formatter/conversion/exit dependencies. Original absolute layout and
executable equality remain open. See [the native setup evidence](ghidra/windows_race_setup_native_matching.md).

## Native particle, ghost and HUD asset owners

`tools/race_native_assets.py` requires complete497/713/997-byte matches at
2E860/45940/1AF70, their instruction-derived native frames and all three complete
owners. It also requires sole writable80/429-byte text contributions, all18 field
references, no retired/duplicate backing, and seven renewed private numeric labels
in the unchanged3544-byte race readonly contribution. All earlier checks remain.

Production binds only qualified FPO debug fields on complete-owner copies while
retaining existing race frame bindings, then checks actual retained code, operands,
frames and text permissions/bytes/relocations. Default runtime libraries remain
pinned. Original layout, native acceptance and executable equality remain open.
See [the native asset evidence](ghidra/windows_particle_ghost_hud_native.md).

## Native sprite and billboard particle frames

`tools/race_particle_frames.py` requires complete703/695/767-byte matches at
2E2E0/2E5A0/2EA60, decoded entries/every return, and original0/1/5-local-word
frames. Completion and the actual-index gate enforce every complete owner/body.
Production applies only eight qualified FPO debug-byte changes after all prior
race frame bindings and verifies actual code, operands, ownership and native FPO.
Existing data/mesh/particle assertions and backing remain; seven renewed private
labels retain identical3544-byte readonly storage and all earlier guards.
Original absolute layout, native game acceptance and executable equality remain
unfinished. See [the integrator evidence](ghidra/windows_particle_integrators_native.md).

## Native volume, quad and elimination effects

The mandatory race_particle_frames registry now covers six whole bodies, adding
2AA00/31D00/44890 and their6/18/1-word native frames. Production binds nine new
qualified debug bytes after prior bindings and verifies actual code/operands,
ownership and frames. No earlier check is removed. The native-asset guard requires
the complete3532-byte readonly contribution: all retained bytes/offsets are
unchanged, and only a proven unreferenced12-byte compiler literal/alignment tail
is retired. Extra bytes, including that trailer, fail the full contribution check.
All old assertions and game backing remain. Original layout and executable equality
are unfinished. See [the native effect evidence](ghidra/windows_race_native_effects.md).

## Native attached particle, control burst and surface voice

The mandatory race_particle_frames registry now requires nine complete bodies,
adding32BB0/43320/44FA0 and their7/1/1-word frames. Every entry and every return tail
is checked; surface voice requires both original exits at offsets715 and790.
Production binds nine additional qualified FPO payload bytes after prior bindings
and verifies actual code, operands, ownership and frames. All old guards/assertions
remain. The complete3532-byte race readonly contribution is unchanged, with seven
private names renewed from actual definitions. Default runtime libraries stay
pinned. Original absolute layout and executable equality remain unfinished. See
[the attached/burst/voice evidence](ghidra/windows_attached_burst_voice_native.md).

## Native vehicle setup, visual frame and periodic emission

The mandatory race_particle_frames registry now requires twelve whole bodies,
adding1E740/35350/44450 and their1/2/0-local frames. Saved registers and EBP usage
follow original instructions/FPO; all nine earlier flags/guards remain. Production
binds eight additional qualified debug bytes and verifies actual code/operands,
ownership and frames. All old layout assertions and game backing remain.

The native-asset source/linked guards also require the complete64-byte readonly
configuration view at479950, including values and zero cells without direct reads.
The ordinary C aggregate, source/linked ownership, all three field operands, readonly
permissions and pointer absence are mandatory. The full source readonly contribution
is3572 bytes, with actual private identities qualified from the changed layout.
Unreferenced original data is preserved. Original absolute layout and executable
equality remain unfinished. See [the vehicle effect evidence](ghidra/windows_vehicle_effects_native.md).

## Complete Doppler numeric view

The native-asset source/linked checks require the56-byte readonly view at479F30,
including its1.0 and opaque zero cells without direct operands. An ordinary C
aggregate preserves all seven fields and original spacing; the complete updater
and all eight actual source/linked operands remain mandatory. The full readonly
contribution is3588 bytes, exactly the prior contribution plus the16 missing
original bytes. Every prior value, configuration view, frame and layout assertion
remains. Function totals do not increase for numeric data. Original absolute layout
and executable equality remain unfinished. See [the Doppler data evidence](ghidra/windows_doppler_numeric_view.md).


## Native resolution configuration and shared error text

The mandatory native-frame registry additionally requires the complete1021-byte
Race_ConfigureScreenResolution at3DEA0, its one-DWORD local frame, all four returns
and original FPO140F. Only three new qualified debug payload bytes are bound.
All prior frames and layout assertions remain mandatory. The existing resolution
numeric guard retains six m64 reads and three independent mode/palette paths and
now also requires one writable32-byte error text owner with all seven original
push consumers across race/platform. Source and linked text ownership/bytes are
checked; duplicate compiler-pooled storage is rejected. The complete3588-byte race
readonly contribution and all seven numeric identities remain unchanged in value,
offset and consumer sites; only actual compiler-private names are renewed.
See [the native resolution evidence](ghidra/windows_resolution_native.md).

The unchanged43-byte easing helper358E0 now compiles in race_easing.c; its canonical
sample/scale data remains in race.c. Source/module/order ownership follows the
actual complete unit. Both its match and the existing64-byte heading match remain
mandatory. The shared public declaration is checked after the C definition to
preserve the qualified VC4.2 x87 operand schedule.

## Private default-library BSS correspondence

The mandatory `tools/vendor_private_bss.py` linked audit accounts for six complete
pinned LIBC BSS contributions, 505 bytes plus original natural alignment, and all
66 original incoming operands. It reads archive members as evidence and emits no
replacement object. Original and linked placement are reported separately; the
current 520-byte linked tail still differs from the original 528-byte span inside
the shared zero domain. This audit grants zero source matches. Existing layout,
COMMON, code/data/frame and library checks remain strict. See
[the private runtime data evidence](ghidra/windows_runtime_private_bss.md).

## Recovered private runtime member selection

Production selects the two real locale-data roots before six real private-BSS
function roots and requires original member order in the linked audit. Existing
original code/operand/data/COMMON/font checks remain mandatory. The current524-byte
library tail still differs from the original528-byte span; relative and absolute
placement remain unfinished. Preparation binds both arguments.json and exact
response bytes; the consumer validates them before its support compilation. No
runtime implementation,
replacement object or source matching credit is introduced. See
[the qualified member-order control](ghidra/windows_runtime_bss_member_order.md).

## Mixed C/C++ table-walk owner

The direct table-walk core uses C++ with C linkage; its historical language and
original source boundary remain unknown. The C resource parent keeps its data,
four enumeration wrappers and all established code. Calibration retains all20
prior cases and adds both core functions, for22 cases across14 owners. Original
range, data, frame, source-form, library and actual-index checks stay mandatory.
See [the table-walk recovery](ghidra/windows_graphics_table_walk_cpp.md).

## Shared startup and font text

The mandatory `tools/startup_text_storage.py` source/linked checks require the
complete444-byte writable text span at498820: banner0, display-error36 and the
existing380-byte system-font text at64. The ordinary resources-owned C aggregate
retains every original zero cell and all18 incoming field operands across the
complete platform/resource owners. Standalone pooled formats and the retired
font-text backing fail closed. All earlier code, frame, data and library checks
remain mandatory. This restores relative data layout; resource startup remains
byte-different and original absolute placement/executable equality remain open.
See [the shared text evidence](ghidra/windows_startup_text_span.md).

## Compiler-generated close post

Game_PostClose12530/21 uses ordinary C under the existing G5 profile, retaining
every protected code/reference tuple and data identity. Its natural FPO106 agrees
with the original. Calibration retains all22 prior cases and adds this23rd case
across the same14 owners; all earlier comparisons and bounds remain enforced.
See [the native close-post evidence](ghidra/windows_platform_post_close_matching.md).

## Compiler-generated media/state initialization

Game_InitState184C0/60 uses an explicit C load/increment/volatile-store lifetime
under the existing G5 profile. Every instruction/data byte and raw frame remains;
two compiler-local labels retain identical targets. Calibration retains all23
earlier cases and adds this24th case across the same14 complete owners. Source
form, complete extent, data/frame, library and actual-index checks stay strict.
See [the state-loop evidence](ghidra/windows_platform_init_state_matching.md).

## Compiler-generated network list cleanup and header context

Network_DialogFreeListItems5A710/131 now uses ordinary C with all20 complete
network matches retained. Distinct loop lifetimes and a second loop-end update
produce the original scheduling; native compiler FPO140C replaces the naked zero
flags. All code/data/publics and other frames remain. Calibration retains24 prior
cases and adds the25th across15 owners. Source-only trials retain production
header paths; when those paths change, an unchanged copied-header control must
separate context changes from semantic regressions. No instruction normalization
or comparison rule changes. See [the cleanup evidence](ghidra/windows_network_dialog_lists_matching.md).

## Compiler-generated network shutdown and SDK model

The complete network C owner selects the pinned SDK STRICT handle model before
Windows includes. A consistently ordinary session cell and real sender declaration
order recover both97/104-byte shutdown bodies while preserving all20 functions.
Two complete66-owner controls retain804 bodies,791 frames and all storage/publics.
Private GUIDS25560 is qualified from the same complete16-byte field at47B590;
old aliases and own-section label checks remain. The25-case calibration bound,
profiles, default libraries and every prior comparison stay unchanged. Historical
language/SDK flags remain unknown. See [the C evidence](ghidra/windows_network_shutdown_c_recovery.md).

## Compiler-generated network send

The complete network owner now emits Network_Send5A140/168 from ordinary C.
The direct vtable call uses the already qualified ordinary session cell; a shared
invalid-slot exit retains the original error block and all sibling schedules.
Two full66-owner controls preserve804 code/reference tuples,791 frames and all
storage/publics. Headers, bindings, compiler/SDK model,25 calibration cases and
comparison rules remain unchanged. See [the evidence](ghidra/windows_network_send_c_recovery.md).

## Compiler-generated DirectPlay dialog callbacks and join

Provider5A7A0/140, session5AC40/134 and join5A8A0/289 use ordinary C with the
existing SDK/session-cell model. A full name clear followed by the observed second
long-name zero recovers join. Three natural frame records agree with the original;
788 other records, all raw instructions, code flags, backing/publics and prior
matches remain. Headers, bindings, profiles and25-case calibration are unchanged.
See [the evidence](ghidra/windows_network_callback_c_recovery.md).

## Deterministic linker guest heap

The pinned source-built Linux LINK host initializes fresh guest heap allocations
and realloc growth while retaining existing payloads. This explicit build
condition prevents LINK4.20's unwritten MISC reserved bytes from depending on
heap reuse. The compiler, complete-unit arguments, objects, libraries and raw
output comparison remain unchanged; nonzero reserved bytes still fail closed.
Both source patches and the host executable are hash-locked, and the heap patch
belongs to the conservative build-input closure. Native historical host behavior
remains unknown. See [the independent host and raw-link controls](ghidra/windows_linker_heap_reproducibility.md).

## Compiler-generated packet owner and native dialog dependencies

Send/receive/system/player dispatch share the unchanged network.h in the
semantic network_transport.c owner; session/data/poll/dialog ownership remains
network.c. Four database/module/native-order source paths follow the actual
definitions. Receive184, host369 and enumeration225 have ordinary C and native
1/109/24-local frames; direct dialog imports let VC4.2 retain its own cache.
Two complete67-owner canonical controls retain all804 instruction/reference
bodies,791 frames, full backing/publics and733 matches. Only three native frames
change; all old assertions and25 calibration cases remain. Historical boundaries
and language stay unknown. See [the evidence](ghidra/windows_network_transport_c_recovery.md).


## Retained runtime C linkage

The four retained float/inverse-trig entry headers preserve the pinned SDK and
LIBC C symbol identities under C++. Two include-order ABI controls emit exactly11
canonical references without code; old headers reproduce five SDK conflicts and
six decorated intrinsic references. Game linkage, frontend, types, assertions,
libraries and the25-case calibration remain unchanged. Complete production-path
owner/code/data/frame/link gates remain mandatory. Natural C++ race compilation
still has an existing naked-function C2202 diagnostic; original language remains
unknown. See [the linkage evidence](ghidra/windows_crt_entry_c_linkage.md).


## Compiler-generated notification tick

The existing complete race C owner emits Race_UpdateNotifications41210/54 with
all804 game code/reference bodies retained. A cached elapsed value before the
direct duration read preserves compiler context; unsigned tick arithmetic retains
word wrap. Its natural EBX frame matches original0103; all other frames, data,
publics, private identities, assertions, headers, profiles and25 calibration cases
remain protected. C/C++ controls do not establish original language. See
[the complete evidence](ghidra/windows_notification_tick_c_recovery.md).


## Compiler-generated race notification insertion

Race_AddNotification41170/152 uses ordinary C in the existing complete owner.
A cached qualified scan view and independent live publications retain the original
unchecked formatting and field order. The matched caller34190 keeps its memory-first
signed comparison through an equivalent C predicate. Seven private numeric names
follow verified same-offset/full-backing identities; every prior assertion, address,
value, header, library and25-case calibration bound remains. Contextual changes to
13 already-different bodies remain unfinished. See
[the source/binding evidence](ghidra/windows_notification_insertion_c_recovery.md).


## LISA filter prototype and definition agreement

VC4.2 C++ overload resolution requires the filter declarations to repeat the
three volatile pointer-object qualifiers already present in their definitions.
The paired copied-header C control and canonical production-path trial preserve
all code/references, storage, frames and interfaces. SDK C++ overloads stay outside
experimental game C linkage. Production keeps its C frontend. Explicit extern on
actual initialized const definitions separately qualifies the C++ comparison
identities; production C++ code/frame/link adoption remains unfinished. See
[the original ABI and compiler controls](ghidra/windows_lisa_filter_prototype_qualification.md).


## Retained runtime exit C linkage

The four SDK/default-library exit declarations retain guarded C linkage under
C++. Eleven complete-owner and six code-free ABI controls cover both SDK include
orders, four canonical runtime references and eighteen real HUD caller operands.
Canonical C code/references, all frames, data and existing source forms remain
protected; runtime routines stay external provenance. This guard determines no
original game language and changes no production frontend. See
[the complete qualification](ghidra/windows_crt_exit_c_linkage.md).


## Compiler-generated resource callback byte gates

The five resource callback formals and their typed table use the observed event
byte while retaining the two-DWORD cdecl dispatch. Ordinary C now emits the
42-byte45B0/45E0 gates; coherent signed/unsigned and copied-header controls retain
all114 owner code/reference tuples, frames and backing without new warnings.
Keep the25-case corpus, every established match and full canonical/index/link
gates. Historical C/C++ language and byte signedness remain unknown. See
[the complete evidence](ghidra/windows_menu_resource_event_c_recovery.md).

## Restore callback frame metadata

The existing menu frame producer also derives the restore callback4740/65 frame
from its complete matched body and unique authenticated original FPO record.
Its nine-byte prologue and three saved registers give flags0309. Only the verified
link-copy debug record changes; compiler objects, game instructions, storage,
source forms and all earlier frame bindings remain protected. Foreign-section
aliasing, overlapping placeholders and incorrect linked ownership/frames fail
closed. The twelve complete C/C++ owner controls do not qualify a source or owner
replacement. See [the frame and compiler evidence](ghidra/windows_menu_settings_event_schedule.md#restore-frame-metadata-and-complete-owner-cc-controls).

## Menu private-register bridge and native frame absence

The32-byte menu raster bridge C720 uses a compiler-managed frame/result/return
around its existing private-ESI inline assembly. Its complete match and original
FPO absence are mandatory in source/link checks, including alias/removed-row
rejection. Nine private numeric names follow identical backing/offsets and
authenticated original cells; CDP guards retain all original values/operands.
All prior matches, layout assertions, data, source forms and25 calibration cases
remain protected. This is hybrid recovery; the callee and already-different
siblings remain unfinished. See [the complete evidence](ghidra/windows_menu_raster_bridge_c_frame.md).

## Compiler-managed private-register initializer bridges

The two27-byte public initializers2BE0/3E6A0 use named C parameters and Creturn1
around their existing EAX/EBX/ESI private call. All whole-owner code/references and
backing remain; two natural compiler FPO0202 records replace naked placeholders.
Mandatory source/linked guards require complete matching bodies, unique original
and compiler frames, real linked owners/extents and exact native FPO fields.
The ten earlier private LISA frame adjustments and menu32-byte absence check stay
mandatory. These are hybrid recoveries, with no new function or assembly-free
credit. The race32-byte candidate remains unadopted on a protected caller mismatch.
See [the complete evidence and bounded exclusions](ghidra/windows_small_raster_bridge_frames.md).
