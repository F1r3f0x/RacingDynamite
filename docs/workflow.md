# Windows pure C port workflow

Run `python tools/port_check.py` in a public clone. The authored records are in `tracking/records/`. Use `python tools/port_records.py bootstrap` to build the local SQLite cache. To export edited records, run `python tools/port_records.py export --from-db DB --to DIR` with a new destination path and review the diff. Keep private inputs and build evidence outside Git.

On local master run `python tools/port_status.py --remaining` for the qualified worklist or `--rva RVA` for one function. Status uses the committed tree's private receipt. It reports inherited pure C implementations and reviewed behavioral acceptances. Each qualification generates a private per-tree HTML dashboard alongside its receipt. The status output includes its path. The frozen import is available with `--baseline`. The local branch `archive/byte-matching` preserves the byte-matching workflow at `ea68b28`, including its comparison dashboard and reproduction instructions.

## Port and verify a function

1. Inspect the authenticated Windows original, its callers, observable effects, data and ABI. Prefer a target with a testable caller in a playable subsystem. Record the scope, assumptions and coverage gaps.
2. Write readable assembly-free C in a complete production `.c` owner. Update ownership, declarations and consumers when moving C++ code. Keep the pinned VC4.2 compiler, explicit `/TC`, production linker and hash-locked runtime. Preserve return values, caller-visible registers, side effects, error paths and evidenced bugs.
3. Test the original and candidate on identical inputs. Compare observable results and ordering, add a function-scoped mutation that the tests detect, and exercise a native caller. Register the contract in `tools/port_behavior.py`. Store its reviewed scope, exclusions, fixtures and private evidence hashes in `tracking/behavior/<rva>.json`. Keep incomplete work partial. Record the first observable difference and the evidence needed to revisit it.
4. Update the relevant game docs in the same commit when a port establishes or corrects a behavioral fact. Link the evidence and describe its limits. Update the README when project scope, setup, commands or verification instructions change.
5. Stage explicit files and use the normal commit hook (`git config core.hooksPath .githooks`). Run under the workspace storage launcher with authenticated inputs and pinned tools. For a standalone staged check use `python ../run-build-scratch.py --private-wine -- sh .githooks/pre-commit`. The hook selects the shared renderer runtime before invoking `tools/workflow.py check --staged`. It rebuilds all owners, verifies the actual compiler frontend, links the game, and replays every accepted contract using the fresh production link. Contracts sharing an owner reuse one independent build. The tested body and relocations must belong to the production code. Failed behavioral controls, build or ABI failures, and regressions toward assembly block qualification.
6. Promote a clean qualified topic with `python tools/port_behavior.py --merge-master /path/to/master-worktree`, or verify the local master commit with `python tools/port_behavior.py`. Refresh status after promotion.

Apply the same behavioral standard to every new conversion, including previously machine-code-identical assembly and C++. Changes to compiler register allocation, instruction selection, code size, and image layout are acceptable. Preserve real dependencies such as interior dispatch targets while their callers still use them.

The cutover carries forward the previously qualified pure C definitions listed in `tracking/inherited_c.jsonl`. A changed inherited definition needs behavioral review. Unreviewed C stays on the worklist. A receipt records the current build and each scoped replay. Whole-game execution remains a separate milestone.

## Before a private build

On the prepared Linux workspace, run these commands from the port checkout. The
launcher counts both the workspace and external scratch. The hook runs the
preflight inside the pinned renderer environment before compiling the staged
sources. The standalone diagnostic also checks the local hook configuration.

```sh
python tools/workflow.py install-hooks
python ../run-build-scratch.py -- uv run --frozen python tools/port_doctor.py
python tools/port_evidence.py
```

Set `IGNITION_ORIGINAL` to the absolute path of the authenticated executable
for a linked worktree without its own installation. The compiler defaults to
`../toolchain/msvc420`. Each compiler process logs directly to its own file.
An invocation waits for the foreground compiler, checks its exit status and
hashes its object. The ABI check also binds its compiler log. A normal commit
runs the staged gate once. A separate pre-commit run produces another full
qualification.

Public CI runs `python tools/port_check.py --base REVISION` with the pull
request base or previous push tip. For an initial push without an earlier tip
it uses the first parent if one exists. Locally, use a known base such as
`origin/master` to check the working tree. The private hook compares the
frozen index tree with HEAD. Both paths reject removed acceptances and changes
to frozen import records. Public checks do not require the private executable.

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
production artifact hashes, complete-owner objects and native control images.
It reports allocated bytes and logical bytes in byte-identical extra copies
inside that proof directory. Hard links count once. Logical duplicates
do not predict physical savings on a copy-on-write filesystem. The command
never packs, replaces or removes files. Keep the qualifying worktree and its
private build directory available after promotion. Status and promotion search
linked worktrees. On hosts without mount namespaces, the gate copies products
before publishing the receipt and resolves recorded paths against that stable
directory. Hashed reports keep their original bytes.

See [whole-game smoke tests](game_smoke.md) for the separate startup and
gameplay milestones.
