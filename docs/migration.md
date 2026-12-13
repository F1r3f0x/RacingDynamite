# Provenance and restoration

The new root imports local branch `decomp`, commit `934046066e8e435618405af8a829a2d3d161494d`, tree `74e2c3870b7b54e83addfea0bb00fa91f4efdaa6`. The existing GPL license, author list, annotations and third-party notices accompany the recovered source.

`tracking/import.json` records the authenticated game hash, previous production image and exact comparison snapshot. `tracking/baseline.jsonl` holds the 803 imported function dispositions. The accepted union was 269,104 bytes across 733 functions. Seventy differed. The previous 996 tests and 25 calibration cases belong to that historical qualification. Behavioral port acceptance starts at zero.

The five authored SQL tables are represented losslessly in `tracking/records`. Function records are grouped by module ID and sorted by RVA. Explicit disjoint ranges retain ordinal order. Matching and verification run history lives in the private archive. SQLite, dashboards, compiler output and inventories are generated locally. Public tracking never labels imported evidence as a freshly run comparison.

The private archive is keyed by the legacy commit prefix `934046066`. It contains a ref manifest, Git mirror, path-indexed evidence shards, restore script and a replay bundle. Maintainers can restore the historical working tree from the mirror, rehydrate evidence at its recorded paths and reproduce the selected partial. A local mirror shares immutable objects with its source and requires a separately stored copy for device-loss recovery. The public LISA patches recover the exact production-owner deltas without those private inputs.

Only reviewed text inputs belong in Git. The initial size guard permits 2 MB per file and 25 MB total. Public CI requires no game binaries. Keep the original executable, assets and toolchain private. Supply the executable from your own installation and check its SHA-256 against `decomp/target.json`. The compiler and Linux link host are independently checked against `decomp/toolchain.lock.json`.

The frozen planner exposed blocker records for 35 of the 70 differing functions and selected parents for two. The source records keep the evidence paths, hashes, reviewed tree and revisit condition. The one pre-existing stale ranking appears in `tracking/handoffs/import-notes.json`. The older external pre-squash backup mentioned in the legacy storage notes was unavailable at the recorded location during this cutover. The freeze covers the current checkout and locally available Git objects.
