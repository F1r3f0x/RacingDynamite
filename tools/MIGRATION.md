# Matching migration

The active Windows byte-matching workflow is documented in
[docs/workflow.md](../docs/workflow.md). The pre-migration tree is tagged
`migration/bytematching-baseline-20261106`.

The exact cleanup list is [matching_cleanup.json](../docs/matching_cleanup.json).
No DOS scripts remain queued for adaptation. Old behavioral evidence is historical;
new comparison results live in SQLite matching_runs and generated progress exports.
