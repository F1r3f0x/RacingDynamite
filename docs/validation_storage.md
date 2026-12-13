# Validation storage and retention

## Member bundles and compressed traces

`validation_bundles.py` supports version 1 validation bundle manifests. Each
logical filename references an immutable stored member, its encoding, and both
stored-byte and decoded-content hashes and sizes. Identical captures can share a
member across roles and runs. Gzip members use deterministic headers. The trace
writer consumes one already-compared case at a time; callers remain responsible
for executing every assertion before yielding it.

Worker sealing, contract receipts, historical qualification and tracking hashes
include bundle member bytes, so a surviving manifest cannot conceal a missing or
corrupted member. Existing ZIP evidence remains supported and unchanged. Export
a bundle (or copy a checked legacy ZIP) with:

```bash
uv run python tools/validation_bundles.py export build/path/proof.bundle.json /path/to/output.zip
```

Export streams and verifies members, uses an exclusive destination publication,
and refuses to replace an existing output. Bundle/trace infrastructure does not
itself change any verifier assertions or establish new validation evidence.

Validation still executes the selected contracts and compares the authentic
original with reconstructed code. Storage deduplication never substitutes a
previous execution for a fresh one. Existing selection/qualification rules,
assertions, coverage, timestamps and compiler/input freshness checks still apply.

## Layout and publication

- `build/validation-tmp/<run>/<build|runtime>/<contract>/`: private, writable
  compiler and probe products. Originals in `Ignition/` remain protected.
- `build/workflow/runs/<run>/`: execution reports, configuration, suite manifest
  and diagnostic logs. Historical paths continue to resolve after migration.
- `build/validation-store/objects/sha256/<prefix>/<hash>`: immutable bytes shared
  across executions. Writers publish completed, flushed files without replacing
  existing objects; readers verify hashes. A shared object is never a writable
  compiler input/output or a hard link to a worker's file.
- `build/validation-store/manifests/<run>.json`: the durable inventory used for
  restoration and retention. It is separate from the fidelity proof manifest.
- `build/validation-store/aliases.sqlite`: logical historical paths mapped to
  their original bytes. This is storage metadata, not the reconstruction database.
- `build/validation-store/summaries/`: explicit summaries of expired runs. An
  expired summary cannot satisfy an evidence check.

Each worker validates private artifacts, publishes their objects and then writes
its report. Schema 2 reports store repeated configuration, input maps, input lists
and details once, referencing them by hash. The reader reconstructs the same
logical schema 1 records for the existing auditor. Schema 1 reports remain valid
and are never rewritten by migration.

Artifact preservation includes nested auxiliary attestations such as
`chain_artifact`/`chain_artifact_sha256`, `{path, sha256}` references and path/hash
maps. Their original logical paths remain in `artifact_origins`; their details
point to verified immutable objects. Referenced diagnostic files are also kept.
Referenced diagnostic directories become content-addressed file inventories;
the inventory records the original directory and every member object. Paths
already absent at publication are listed explicitly as unavailable diagnostics,
never as evidence. Cleanup rejects unresolved temporary references. Legacy
auxiliary attestations participate in audits, proof closures and staged receipts.

The result owner verifies worker attribution, current configuration, coverage and
proof receipts before recording the suite's result rows and SQLite proof anchor
atomically. Only after successful publication and worker exit are temporary
directories removed. Required artifacts, inputs and the complete report dependency
closure are checked and preserved. Successful runs discard unreferenced compiler
intermediates, prewarm snapshots, fixture copies and raw traces after their proof
artifacts have been sealed; those disposable files are not archived automatically.
Failures publish their complete diagnostics. An exclusive maintenance pass can
remove verified loose duplicates after their owners exit. Storage failures cannot
rewrite already published proof bytes.

Shared OS leases cover suites, workers and tracking writes. Maintenance requires
an exclusive lease. Process exit releases a lease; age, a PID string or the
existence of a claim file is never sufficient to identify an abandoned process.
Legacy `completion.lock` claims cause maintenance to refuse work until the
completion owner resolves them. Coordinate with other chats before touching a
shared checkout, SQLite, Git index, Wine desktop or Ghidra project.

## Rollout and baseline

1. Integrate readers and publishers from a reviewed isolated change at a clean
   checkpoint. Preserve the pre-change database, reports and tool configuration.
2. Run the applicable unit tests and a real complete validation renewal, then the
   fidelity auditor, export and export check. Harness changes invalidate old
   configuration/registry freshness; do not relabel historical proofs as current.
3. With no active completion, record a stable inventory and audit result. Pin
   historical qualification runs, investigation checkpoints and transfer snapshots
   before enabling expiry. Include databases held outside the checkout using
   `--protect-database` for manual collection. Enabling automatic collection
   preserves those explicit external roots. Manual collection and status also honor
   configured external databases, even when automation is disabled; missing roots
   prevent collection.
4. Migrate one run, verify its restored bytes and audit, then migrate the remainder.
   Compare the same auditor against the same code/database before and after.
5. Inspect collection's dry-run, apply it, repeat audit/export checks, and only
   then enable automatic retention. The configured periods must match that first
   manual collection, including its explicit external database roots.

The current SQLite database, database backups under `database/` and
`build/workflow/`, Git HEAD/index/stash databases, pinned runs and transitive proof
dependencies protect their referenced files and content-addressed objects. Logs mentioning an ID do not create
proof dependencies. Unregistered executions are conservatively protected until
inventoried. Restore or explicitly pin any additional historical checkout whose
evidence must remain accessible. Expiry is a policy decision, not a claim that
older validations were incorrect.

## Commands

Use the project's activated Python environment. Replace RUN with a real
32-character hexadecimal execution ID. Migration and collection default to
dry-run; `--apply` is required to mutate storage.

```bash
uv run python tools/validation_retention.py status
uv run python tools/validation_retention.py register --run RUN
uv run python tools/validation_retention.py register --run RUN --apply
uv run python tools/validation_retention.py migrate --run RUN
uv run python tools/validation_retention.py migrate --run RUN --apply
uv run python tools/validation_retention.py restore --run RUN
uv run python tools/validation_retention.py restore --run RUN --apply
uv run python tools/validation_retention.py pin --run RUN --reason 'qualification checkpoint' --apply
uv run python tools/validation_retention.py collect
uv run python tools/validation_retention.py collect --protect-database /path/to/snapshot.db
uv run python tools/validation_retention.py collect --apply
uv run python tools/verify_fidelity.py
uv run python tools/db.py update --check
uv run python tools/validation_retention.py enable --apply
```

Default retention is zero days for replaced successful history and seven days for
failed, incomplete or exploratory diagnostic runs. Existing automatic policies
keep their configured windows until explicitly changed after a manual collection. A successful run is eligible only if a later
intact complete certification for the same target covers the older proof. The
current qualified selective certification can replace same-registry history:
retained receipts keep their exact original identity and timestamp, while
executed contracts must have newer proofs. The normal complete-proof validator
checks the current certification and its full-shadow qualification before this
authorizes expiry. If replacement cannot be established, the run
is retained. Referenced files survive independently of unrelated files in the
same expired run. Explicit pins retain the entire inventoried run and its closure.
Objects without attribution to an eligible expired run are also
retained. Active proof roots and pins override age. SQLite root discovery reads
nested JSON, including whitespace-prefixed text, JSON strings and encoded blobs.
After successful workflow completion releases its lock, enabled automatic
maintenance collects unreachable objects. A competing lease defers maintenance;
it does not alter the validation result. Disable it with:

```bash
uv run python tools/validation_retention.py disable --apply
```

Migration copies all historical bytes into verified objects before committing
aliases and removing loose duplicates. It can be resumed after interruption.
Restoration recreates files atomically and refuses to overwrite different bytes.
Retention expiry is deliberately different: expired unreferenced objects cannot
be restored without an external backup. Preserve a transfer backup through the
initial rollout and rollback window.

`status` is read-only: it creates no store, lock, index or report. It reports logical
and allocated file bytes, reclaimable bytes, protected paths, per-run retention
reasons and unmanaged workflow/runtime directories. Allocated bytes cannot measure
exclusive ownership of shared filesystem CoW extents. A live publisher prevents a
consistent maintenance snapshot; retry after it exits. Unknown named diagnostic
folders and structured references from them remain protected.

`register` inventories an explicitly named failed/interrupted execution only after
an exclusive maintenance lease is acquired. Age and PID files never establish
abandonment. Successful historical runs use `migrate`. Collection preserves compact
summaries and writes a durable pending-deletion journal before removing aliases or
objects. Resuming recomputes protected roots; it does not blindly replay deletions.
Historical proof/report bytes and execution identities remain unchanged.

Future exploratory checks belong to managed diagnostic runs:

```bash
uv run python tools/validation_diagnostics.py --contract verify_lisa_scene_pipeline
```

The runner uses fresh supervised workers and private output directories; it never
records authoritative SQLite results or qualifies selective certification. Its
successful reports retain their complete proof closure, and diagnostics expire
after seven days unless referenced or pinned. A passing exploration does not
replace completion's required certification.

## Transfer and rollback

Copy the entire `build/validation-store/` with the current database, required
unmigrated `build/` evidence, source checkout, original assets and analysis project.
Copying only the Git repository or only the object directory is insufficient:
aliases, inventories and policy/pins are needed too. Never transfer concurrently
with publication, collection or tracking writes. Run the normal auditor on the
destination; a different host may require fresh native validation.

Before restoring older tooling, disable automatic collection and restore the
required migrated historical runs. New schema 2 reports require the compatible
reader; retain that reader or restore the complete pre-change checkpoint rather
than trying to reinterpret them with old tooling. Storage relocation does not
rewrite an old proof's hashes, execution time or accepted status.


## Compiler cache and timing diagnostics

`build/validation-cache/` contains bounded, rebuildable immutable recipes rather
than proof roots. Reports embed original compilation provenance so cache eviction
does not invalidate certified evidence. See [the cache workflow](workflow.md#immutable-compiler-cache).
New command logs classify object/import-library/response intermediates explicitly;
only being mentioned in a command no longer archives those disposable files.
Generated sources and explicit evidence artifacts still remain sealed.

Timing sessions now publish managed diagnostic runs under
`build/workflow/runs/<id>/timing-report.json`. A shared publisher lease lasts until
all child events have been aggregated and the diagnostic inventory published.
Automatic collection requested by completion runs after that lease is released.
Existing `build/workflow/timings/` and named captures are not silently adopted or
deleted; the status inventory identifies them for reference review first.

A later full certification may replace unreferenced successful history across a
registry update only when it covers every older contract/RVA/evidence outcome
with at least the older case counts and fresh execution identities/timestamps.
Selective runs cannot replace history across a registry change, and incomplete
runs never establish replacement. Protected database,
qualification and pin roots still retain their exact historical proof closure.
Disabling automatic maintenance preserves configured external database roots.

Version 3 shadow comparisons include the exact baseline receipts as proof
dependencies, alongside the freshly executed reports. Qualification and its
retention roots preserve and verify both artifact closures. Missing or corrupt
baseline evidence revokes qualification; older comparison formats remain
readable as historical evidence but cannot qualify this rollout.
