# Historical reconstruction storage audit and proposal

**Historical context, not a worker configuration or active delegation policy.**
Retained for existing receipts and preservation plans. The workspace `AGENTS.md`
and scratch launcher govern current command lifetime and retained evidence. No
cleanup or migration is performed by restoring the workflow.

The former `tools/reconstruction_storage.py` audit is retained in Git history with
its receipts. Current work follows the workspace storage instructions directly.

---

# Reconstruction storage policy

Worker concurrency must not multiply persistent checkouts, Wine installations,
database copies or duplicate artifacts. Keep original binaries, assets, pinned
toolchains, source history and all retained proof dependencies intact. The
workspace AGENTS.md and ../run-build-scratch.py govern command-lifetime scratch.

## Budgets and lifetime

Use an initial2GiB scratch budget per worker and a256MiB durable-output allowance
per ordinary research packet. Record a justified larger budget before a native
capture or large integration job. Limits gate new dispatch; they never kill an
active process or authorize deleting evidence. The20GiB hot-artifact figure is a
post-migration target, not permission to truncate the existing historical store.
Report pre-existing excess separately and track newly retained growth. Escalate
storage plans to the integrator rather than silently retaining an expanded tree.

Run workers in the foreground under the workspace launcher. One worker command
can run its bounded experiments with one private Wine prefix; do not create one
prefix per variant. Ordinary integrator builds/staged verification use the shared
workspace prefix. Private prefixes, candidate checkouts and temporary SQL belong
under RACING_BUILD_SCRATCH/TMPDIR and expire with the command. The launcher waits
for its child and cleans its own scratch; it must not clean another live job.
Never use a global wineserver kill to reclaim one worker's storage.

Keep the compiler/SDK/libraries and authenticated original shared and immutable.
Use reflink copies when available for independent scratch snapshots; never link
a mutable live SQLite database or source file into immutable proof storage.
Retain source through Git commits or reachable candidate trees, not a full checkout
per experiment. database/decomp.db remains tracked and authoritative;
database/dump.sql stays ignored and generated on demand only.

## Durable proof

Retain the actual objects, logs, original inspection receipts and minimal source
snapshots that a retained report references, with complete hashes and context.
Write durable output directly to its final build/ location; do not issue a success
report pointing at a prefix or checkout the launcher will remove. Failed trials
need their concrete findings and necessary reproducing artifacts, not a cloned
toolchain or database. A report's referenced full directory is not automatically
all disposable: inspect the actual dependency paths before changing anything.

New immutable artifacts can be deduplicated by content hash while preserving
recorded paths and actual readable bytes. Use copy-on-write or other verified
safe storage mechanisms; do not make future writes to one artifact alter another
proof. Lost, altered, missing or unrestorable artifacts fail closed. Do not silently
edit old receipts or reference hashes to claim a cleanup preserved evidence.

tools/reconstruction_storage.py provides a read-only size/budget/reference audit.
It does not delete, prune, compress a database, rewrite history or certify all
historical references as understood. Missing/unknown reference formats remain
explicit. Before any later cleanup, enumerate retained report/manifest/document
roots, reachable source/history references and live jobs, then produce a dry-run
candidate list. Remove nothing referenced or unclassified. Verify retained paths,
hashes, tracking freshness and exports after an independently reviewed migration.

## Historical growth and separate maintenance

A read-only2026-11-27 audit reported roughly87GiB build artifacts,62GiB Git objects
and a67GiB separate pre-squash backup. These are directory accounting figures;
Btrfs sharing means they are not promises of physical reclaimable space. Examples
include old expanded checkouts/Wine copies and9GiB of framebuffer captures. These
are audit targets, not a deletion list. The latest scratch launcher left no scratch.

The534MiB tracked database contains1,139 matching reports occupying about520MiB.
An in-memory zlib6 trial round-tripped every payload exactly and reduced519MiB of
JSON to140MiB. Lossless report compression/normalization is a separate migration:
preserve all record IDs, order, original payloads and decoded report hashes,
append-only logical history, freshness checks, baseline protection and exports.
Support old/new readers explicitly and run full tests plus unchanged source/image
preservation checks. Do not silently delete old reports or vacuum every batch.
Git already compresses blobs; database compression is not a corresponding promise
of Git savings.

Use byte-based Git storage checks at clean, idle checkpoints; object-count triggers
alone miss large SQLite snapshots. Packing must preserve commits, referenced
objects, source-recovery history and the pre-squash backup. Any pruning, reflog
expiry, history rewrite, backup migration or large evidence relocation needs its
own explicit preservation plan and validation. No automatic squash, git clean,
blanket rm, age-only retention or external-reference deletion is permitted.

The historical workflow separately referenced a private pre-squash Git archive
named `decomp-before-squash-674372efe4a4/repository.git`. See the availability
note in [the migration record](migration.md). No historical cleanup is part of
the import.
