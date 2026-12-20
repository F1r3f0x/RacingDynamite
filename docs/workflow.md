# Windows pure C port workflow

Run `python tools/port_check.py` in a public clone. The authored records are in `tracking/records/`. Use `python tools/port_records.py bootstrap` to build the local SQLite cache. To export edited records, run `python tools/port_records.py export --from-db DB --to DIR` with a new destination path and review the diff. Keep private inputs and build evidence outside Git.

On local master run `python tools/port_status.py --remaining` for the qualified worklist or `--rva RVA` for one function. Add `--fast` (or on `workflow.py targets --fast`) to check receipt and manifest digests without re-hashing every file in the proof directory; full `port_status.py` and `port_evidence.py` remain authoritative for promotion and audits. Status uses the committed tree's private receipt. It reports inherited pure C implementations and reviewed behavioral acceptances. Each qualification generates a private per-tree HTML dashboard alongside its receipt. The status output includes its path. The frozen import is available with `--baseline`. The local branch `archive/byte-matching` preserves the byte-matching workflow at `ea68b28`, including its comparison dashboard and reproduction instructions.

## Port and verify a function

1. Inspect the authenticated Windows original, its callers, observable effects, data and ABI. Prefer a target with a testable caller in a playable subsystem. Record the scope, assumptions and coverage gaps.
2. Write readable assembly-free C in a complete production `.c` owner. Update ownership, declarations and consumers when moving C++ code. Keep the pinned VC4.2 compiler, explicit `/TC`, production linker and hash-locked runtime. Preserve return values, caller-visible registers, side effects, error paths and evidenced bugs.
3. Test the original and candidate on identical inputs. Compare observable results and ordering, add a function-scoped mutation that the tests detect, and exercise a native caller. Register the contract in `tools/port_behavior.py` or a modular manifest under `tracking/contracts/*.json` (new ports can use `tools/port_harness_v2.py` with reusable dirty-page Unicorn state and address-scoped hooks). Store its reviewed scope, exclusions, fixtures and private evidence hashes in `tracking/behavior/<rva>.json`. Keep incomplete work partial. Record the first observable difference and the evidence needed to revisit it. For quick iteration on the prepared Linux workspace, run `python ../run-build-scratch.py --private-wine -- uv run --frozen python tools/run_pinned_renderer.py -- python tools/port_preflight.py --changed`. This leaves `build/` untouched. With bubblewrap, the launcher scratch parent caches SQLite and unchanged objects unless you pass `--no-cache`. Selected owners always rebuild.
4. Update the relevant game docs in the same commit when a port establishes or corrects a behavioral fact. Link the evidence and describe its limits. Update the README when project scope, setup, commands or verification instructions change.
5. Stage explicit files and use the normal commit hook (`git config core.hooksPath .githooks`). Run under the workspace storage launcher with authenticated inputs and pinned tools. For a standalone staged check use `python ../run-build-scratch.py --private-wine -- sh .githooks/pre-commit`. The hook selects the shared renderer runtime before invoking `tools/workflow.py check --staged`. Under `behavior-v2` (default after the completed initial C port), it compiles all owners with `/TC`, verifies the compiler frontend, links `Ign_win.exe`, and incrementally replays only contracts whose compiled COFF body/relocations, test fixtures, or behavioral verdict changed relative to `HEAD` (carrying forward digest-verified results for unchanged contracts). Set `RACING_FORCE_FULL_GATE=1` to force a full replay of all accepted contracts. Contract replays run in disposable launcher scratch; only the compact production manifest, objects, logs, inventory, and production link artifacts (~10.6 MB/commit) are retained in `build/port-proofs/<tree>/run-*` alongside the receipt and HTML dashboard in `build/port-receipts/`. Refactors and symbol renames are verified directly by the gate without requiring a separate candidate commit or retained `build/<contract>/result.json`, and `inherited_credit()` falls back to compiled COFF relocation-matching against `IGN_WIN.EXE` when a renamed or cleaned-up inherited C body still emits identical relocated machine code. Failed behavioral controls, build or ABI failures, and regressions toward assembly block qualification.
6. Promote a clean qualified topic with `python tools/port_behavior.py --merge-master /path/to/master-worktree`, or verify the local master commit with `python tools/port_behavior.py`. Refresh status after promotion.

Apply the same behavioral standard to every new conversion, including previously machine-code-identical assembly and C++. Changes to compiler register allocation, instruction selection, code size, and image layout are acceptable. Preserve real dependencies such as interior dispatch targets while their callers still use them.

The cutover carries forward the previously qualified pure C definitions listed in `tracking/inherited_c.jsonl`. A changed inherited definition needs behavioral review. Unreviewed C stays on the worklist. A receipt records the current build and each scoped replay. Whole-game execution remains a separate milestone.

### Qualify a group of ports

Use `python tools/workflow.py targets --batch-size 2` to group the remaining
work by source owner. Add `--json` for a list of groups. The last group for
an owner can contain one target. A shared owner saves a second independent
compile, but only group targets whose effects and callers can be reviewed
individually. Related targets in different owners can also qualify together.

Finish each function's original comparisons, mutations and native caller
controls first. Keep each review's own result, hashes and reachable source
snapshot. If the combined version changes a reviewed behavior or invalidates
a caller, refresh that review before proceeding. Stage all corresponding
files explicitly. Use one ordinary commit for the combined index. For
example, with two reviews staged, set the two shell variables to their RVAs
and run the following from the checkout.

```sh
RACING_PORT_BATCH="$first_rva,$second_rva" python ../run-build-scratch.py --private-wine -- git commit -m "Qualify both reviewed ports together"
```

The optional list must match exactly the added and updated verdicts, including
any refreshed reviews. Without it the hook discovers the same set from the
staged tree. The hook checks membership before compilation and validates each
changed review against its original evidence after linking. The gate builds the combined tree once and reruns the entire
ledger against its new production link. Any failure blocks the whole commit.
The receipt lists the reviewed RVAs and the sealed proof includes their
source and report identities in `build/review-batch.json`. A group's size
never grants credit. Each function still needs its own acceptance.

## Before a private build

On the prepared Linux workspace, run these commands from the port checkout. The
launcher counts the workspace, external scratch and retained locations listed
in the workspace's optional `.racing-retained-storage.json`. Its format is
`{"roots":["/absolute/path/to/retained-project-evidence"]}`. Roots must exist;
overlapping locations and shared inodes are counted once. Missing or invalid
entries stop admission. Keep this local inventory outside Git and update it
when retained evidence changes location. This accounting remains a periodic
guard, without an operating-system quota. The hook runs the
preflight inside the pinned renderer environment before compiling the staged
sources. The standalone diagnostic also checks the local hook configuration.

```sh
python tools/workflow.py install-hooks
python ../run-build-scratch.py -- uv run --frozen python tools/port_doctor.py
python tools/port_evidence.py
```

To accelerate full scans on Linux with a C++17 host compiler, run
`python ../run-build-scratch.py -- python tools/workspace_storage.py --install-scanner`
once from the port checkout. The installer compares allocated bytes with
GNU `du` on scratch fixtures, including cross-root hard links, symlinks and a
sparse file. The binary lives under the workspace's `runtime/workspace-usage/`,
keyed by source digest. The launcher checks its hash before use. Without an
installation for the current source, the launcher uses GNU `du`. A corrupt
installation or incomplete scan blocks the build. Both implementations walk
every root before, during and after builds. Neither caches totals between
checks. The 60-second scan timeout and 295 GB stop threshold still apply.

Set `IGNITION_ORIGINAL` to the absolute path of the authenticated executable
for a linked worktree without its own installation. Keep checkout paths
short. The pinned Linux link host failed with LNK1104 at 257 bytes for a
native caller object that linked successfully at 256 bytes. When the
checkout path exceeds 67 bytes, new runs use `build/p/<tree>/run-*` instead
of `build/port-proofs/<tree>/run-*`, saving ten bytes. The receipt records
the layout. Both keep full tree IDs and independent run directories. Very
long paths or new longer filenames can still exceed the limit. Use a shorter
checkout in that case. Keep existing proofs in their recorded locations.
The compiler defaults to
`../toolchain/msvc420`. Each compiler process logs directly to its own file.
An invocation waits for the foreground compiler, checks its exit status and
hashes its object. The ABI check also binds its compiler log. A normal commit
runs the staged gate once. A separate pre-commit run produces another full
qualification.

### Behavioral replay

When every changed file between `HEAD` and the staged tree is documentation
(`docs/`, `README.md`, `CHANGELOG.md`, `AUTHORS`, `LICENSE`) or a top-level
`tools/*.py` script outside the transitive import and `*.py` reference closure
of the gate, hooks, CI workflows, `tests/`, `tracking/`, and `decomp/`,
[`port_private.py`](../tools/port_private.py) skips rebuilding owners and
replaying contracts. It still runs `port_check.check()` (with
`IGNITION_HANDOFF_REPO` pointing at the checkout), `tests/test_port_*.py`, and
fast proof checks on `HEAD`'s receipt, then publishes a receipt referencing
`HEAD`'s proof via `proof_tree`, `reused_from_tree`, and `fast_non_decomp_paths`.
[`port_evidence.py`](../tools/port_evidence.py) resolves `proof_tree` when
present (validated as 40-char lowercase hex). Both `HEAD` and staged dependency
closures are unioned so removing an import cannot bypass the gate, and syntax
errors fail closed. Set `RACING_FORCE_FULL_GATE=1` to force a full rebuild and
replay on any commit.

The gate compiles complete owners and independent contract owners in parallel across isolated Wine workers (up to `RACING_REPLAY_WORKERS`, default up to 8 by host CPU count) and then runs the selected contracts against the fresh production link in the same warm worker prefixes. Under `behavior-v2`, unchanged contracts whose compiled COFF COMDAT digest, test fixtures, and verdict record match `HEAD`'s receipt are reused by digest (set `RACING_FORCE_FULL_GATE=1` to replay all contracts). Each replayed contract runs its reviewed runner in a new process inside disposable scratch, verifies native image digests, case digests, mutation detections, production body and relocations, and deletes transient `smoke.exe`/`.obj`/`result.json` files immediately after verification. Results use ledger order regardless of completion order. Worker failures prevent publication. The gate waits for running workers and their Wine servers before releasing scratch. While `run-build-scratch.py` runs, full-workspace storage scans scale with available headroom (120 s when >= 20 GB below 295 GB, 45 s when >= 5 GB, 10 s below 5 GB) with 10 s scratch-growth checks in between.

The memory-intensive models check the same SHA-256 digests over complete
emulator regions. The ten menu and race reviews that list
[`port_oracle_vm.py`](../tools/port_oracle_vm.py) can reuse a VM across cases.
They restore modified pages and CPU state before reuse. Region hashes combine
the original clean bytes with reads of modified pages in address order.
The [elimination review](../tracking/behavior/0x44890.json), for example,
still uses a fresh emulator for special modes. The refresh checks the existing
case digests, mutation counts and native exits. It adds no gameplay coverage.

Parallel runs start contracts without timings first, then dispatch the
longest previous replays first. Each new receipt records `elapsed_ms`.
For older Linux receipts the gate can estimate time from the creation of
the output directory to the last write of the result. Missing timing data
falls back to ledger order. Timings never substitute for case evidence.

Set `RACING_REPLAY_WORKERS` to an integer from 1 to 16 to tune concurrency.
Use 1 to diagnose a failure with the launcher's single prefix. For example,
run this standalone staged check only when an additional qualification is needed.

```sh
RACING_REPLAY_WORKERS=1 python ../run-build-scratch.py --private-wine -- sh .githooks/pre-commit
```

### Public checks

Public CI runs `python tools/port_check.py --base REVISION` with the pull
request base or previous push tip. For an initial push without an earlier tip
it uses the first parent if one exists. Locally, use a known base such as
`origin/master` to check the working tree. Add `--budget-report` for a JSON
breakdown of tracked bytes against both budgets. The private hook compares the
frozen index tree with HEAD. Both paths reject removed acceptances and changes
to frozen import records. Public checks do not require the private executable.
See the [tracked file budgets](migration.md) for the separate allowance for
reviewed test fixtures. CI warns at 85% of either budget. If a shared test
fixture legitimately changes, run `python tools/port_refresh.py` (dry-run; add
`--apply` under `run-build-scratch.py --private-wine`) to re-verify affected
contracts and update stale digests only when outcomes match identically.

## Refreshing local records

`bootstrap` validates an existing cache. After a checkout or tracking change,
review any authored edits in SQLite first. Export them to a **new** directory
if needed. Run `python tools/port_records.py refresh` to restore the five
canonical tables from Git-tracked records. A changed cache gets a verified
backup in `build/port-cache-backups/` before the transaction. Both local
history tables survive. If a verification would point to a different function,
the command stops and leaves the original database intact. Run `bootstrap`
again to verify the result.

## Private evidence

`python tools/port_evidence.py` checks the committed receipt, linked image,
production artifact hashes, and complete-owner objects (plus native control
images for historical `behavior-v1` proofs). For `behavior-v2` receipts, only
the production manifest, objects, logs, inventory, and production link files
are retained (~10.6 MB per proof). Run `python tools/port_retention.py` for a
read-only classification of retained vs. historical proof runs, or
`python tools/port_retention.py --prune` to delete historical/orphan proof runs,
dangling receipts, and unreferenced `build/*` trial artifacts while preserving
active worktree `HEAD`s, tagged receipts, transitive `docs/` references,
`tracking/behavior/*.json` `review.result` JSON reports, and play/ghost/smoke
directories.

Each fresh runner writes `result.json`. Once the replay checks pass, the
gate stores `result.json.gz` if smaller and likewise losslessly gzip-compresses
auxiliary `model-cases.json`, `cases.json`, and `*/smoke.map` outputs into
`compressed_aux` entries. For each compressed file it writes exclusively,
flushes to disk, reads it back, verifies both hashes and compares the
decompressed bytes with the original before retiring the temporary JSON or map.
The receipt's `result` and `sha256` identify the stored file. Gzip entries
also carry `encoding`, `original_bytes` and `original_sha256`. For either
format use `port_evidence.replay_bytes(Path(receipt['proof']), proof)` to
obtain the verified JSON bytes for an entry in `behavioral_proofs`. Keep
review inputs and previously published proofs at their recorded paths.

After all runners exit, the gate verifies the unpublished proof and records
every relative path and file digest. Within that run only, duplicate native
caller `.obj` and `.lib` inputs that match the same authenticated production
file, or duplicate `candidate/<owner>.obj` inputs matching an authenticated
independent owner build, can share a read-only inode across all variant
subdirectories (`candidate`, `negative`, and auxiliary controls). The original
production and manifest owner files stay independent. Run
`python tools/port_retention.py` for a read-only classification of retained vs.
vault-eligible historical proof runs. Each replacement uses a byte comparison and an atomic rename.
Earlier proofs stay in place. Requalifying the same tree saves its previous
receipt and dashboard in `build/port-receipts/history/` before updating the
current files. Reports, images, logs and distinct
mutations keep independent files. A missing file, changed byte or interrupted
replacement fails qualification before the receipt is issued.

The gate compares the complete directory before and after sharing and rechecks
the behavioral and production evidence. New receipts bind the complete path
and content digest. Status and promotion verify it. Older receipts retain
their existing checks. In the evidence report, `file_paths` counts all file
names and `files` counts distinct file inodes. Within one scan the gate can
reuse a hard-linked file's digest while its inode, size and timestamps remain
unchanged. `allocated_bytes_saved` measures hard-link savings alone.
`original_json_bytes` and `gzip_bytes` compare logical sizes for compressed
reports. Physical savings can differ.

Never edit a retained file in place or change permissions on a shared copy.
Hard links share edits. To inspect independent copies, expand into launcher
scratch with `shutil.copytree` using the default copy function. This preserves
paths and bytes while giving each file its own inode. Run
`python tools/port_evidence.py` from the qualified checkout to audit the
retained proof.

See [whole-game smoke tests](game_smoke.md) for the separate startup and
gameplay milestones.
