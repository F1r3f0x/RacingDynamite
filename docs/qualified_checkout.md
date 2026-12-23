# Checking & Maintaining a Qualified Checkout

This guide covers public repository checks, private qualification receipts, staged pre-commit verification, and optional Windows-oracle comparison tools.

## Check the project

From the repository root, use Python 3.13 or later and Git to check the public records and inspect the frozen import:

```sh
python tools/port_check.py
python tools/port_status.py --baseline
```

In a qualified checkout, use the following commands to see how many pure C functions are verified at the current commit, list the remaining functions, or inspect one port:

```sh
python tools/port_status.py --fast
python tools/port_status.py
python tools/port_status.py --remaining --fast
python tools/port_status.py --rva 0x4b570
```

The former byte-matching workflow is preserved on the local branch `archive/byte-matching` at `ea68b28`. Current counts come from a private qualification receipt for the committed tree. The status output includes the path to its offline C progress dashboard. A fresh public clone can read the [reviewed behavioral verdicts](../tracking/behavior/) and import history. To reproduce a qualification, supply the authenticated Windows executable and pinned VC4.2 toolchain, install dependencies with `uv sync --frozen`, and generate the local SQLite database with `python tools/port_records.py bootstrap`. The window procedure replay uses the authorized Wine runtime with a graphical session for hidden-window dispatch. [Build and verification workflow](workflow.md) · [Import record](migration.md)

## Maintaining a qualified checkout

Use `python tools/port_check.py --base origin/master` to check the working tree against the previous public tip. Run `python tools/port_records.py refresh` after tracking changes to update the local cache with a backup and preserve run history. The [private workflow](workflow.md) explains the guarded preflight and `python tools/port_evidence.py` integrity and storage report.
The workspace launcher's optional `.racing-retained-storage.json` also counts retained project evidence outside the workspace. See the [storage setup](workflow.md#before-a-private-build) before building with such evidence and for instructions to install the optional parallel Linux storage scanner.

Use `python tools/workflow.py targets --batch-size 2` to find ports sharing an owner. [Qualify a group of ports](workflow.md#qualify-a-group-of-ports) with separate reviews and one full staged gate.

The staged gate (`behavior-v2`) compiles all C owners in parallel (default up to 8 isolated Wine workers; override with `RACING_REPLAY_WORKERS`), links `Ign_win.exe`, and incrementally replays only contracts whose compiled COFF body/relocations, test fixtures, or verdict record changed vs `HEAD`. Set `RACING_FORCE_FULL_GATE=1` to force a full replay of all accepted contracts. Contract replays run inside disposable scratch and retain only the compact production proof (~10.6 MB/commit) under `build/port-proofs/<tree>/run-*`. Use `python tools/port_retention.py --prune` to remove unreferenced historical proof runs and standalone `build/*` trial artifacts while preserving active worktree `HEAD`s, tagged receipts, doc references, `review.result` JSONs, and play/smoke directories.

For an optional [HUD bitmap comparison](formats/lft.md#2-windows-ignitionfnt-layout), run the following in the prepared workspace. Supply the installed font and a current independent build manifest for `decomp/src/menu.c`. The four extra cases run separately from staged qualification.

```sh
python ../run-build-scratch.py -- uv run --frozen python tests/hud_text/check_font.py /path/to/IGNITION.FNT /path/to/build.json
```

To compare all six [CDP intro clips](formats/cdp.md) against the qualified local build, provide the authenticated GOG data track. This optional check emulates the two Windows decoders and compares indexed pixels and stream state separately from the staged tests.

```sh
python ../run-build-scratch.py -- uv run --frozen python tests/menu_cdp/check_clips.py /path/to/game.gog
```

[Windows gameplay smoke tests](game_smoke.md) exercise the original and qualified game in a private Wine session. They record startup, menu, loading, non-demo race and return transitions separately. Use `--through race --start-race` to exercise the default selections on an isolated Xwayland display. A complete race requires observing the graphics, sound, finish and results.

For open-ended interactive play, recording [`.GST` ghost files](formats/gst.md) in the original game, loading them into the pure C build, and diffing saved ghosts, see [interactive play and ghost recording](game_smoke.md#interactive-play-and-ghost-recording):

```sh
uv run --frozen python tools/port_play.py
uv run --frozen python tools/port_play.py --target build --load-ghosts
uv run --frozen python tools/port_ghost_diff.py
```
