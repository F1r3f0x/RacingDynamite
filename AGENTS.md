# Working on Racing Dynamite

## Intent
This project follows https://srcmd.org, with the Markdown in `port/md`.
Read `port/md/README.md` first.
- Use Simplified Technical English (ASD-STE100) for all files in `port/md`.
- Update `port/md` first when intent, architecture, or invariants change, and keep the `## File Index` in `port/md/README.md` accurate.
- Keep documentation updated in the same task/commit whenever behavior, architecture, invariants, setup, or commands change: update `port/md/` first, then code, tests, and any affected `docs/` and `README.md` files (do not defer documentation updates).
- Keep formal specifications, reverse-engineering notes, and detailed plans in `docs/`; link to them from `port/md` instead of copying them.
- Use the gitignored `tmp/` directory for ephemeral plans and `TODO.md` notes.

## Current State
- **Windows C89 oracle (`decomp/`)**: Complete — all **803/803** reconstructed game functions are pure C compiled with pinned VC4.2 `/TC` and qualified under `behavior-v2`.
- **Native Linux `x86_64` port (`port/`)**: Phases 7 and 8 complete (**803 functions: 498 verified, 254 partial, 51 missing**, zero live-reachable missing; see `docs/linux_inventory.md`). Portable software 80-bit math (`SoftExt80`, see `docs/soft_ext80.md`) is verified on `x86_64` and ready for future ARM64 (Phase 9).

## Rules
- **Windows C89 oracle (`decomp/`, `tracking/`)**: Never alter frozen tracking baselines or weaken verification. Any edit in `decomp/` must preserve calling ABI, struct layout, side effects, and VC4.2 `/TC` qualification under `docs/workflow.md` (`RACING_FORCE_FULL_GATE=1` for full replay). Prune unreferenced scratch proofs with `python tools/port_retention.py --prune`.
- **Native Linux & ARM64 port (`port/`)**: Keep `port/core/` OS-free C++20 (reusing `decomp/src/` via adapters where layouts match), LP64/alignment-safe, and route all 80-bit extended-precision math through `rd/core/math/x87_trig.h` (`rd_ext80_t`, `RD_EXT80`, `rd_x87_*`) so `-DRD_SOFT_EXT80=ON` stays zero-x87.
- **Verification**: Wrap builds and tests with `../run-build-scratch.py`. Run the full CTest suite for the selected configuration (25 tests with SDL3, 20 without) and the relevant `port/tests/replay_*.py` scripts. See [the testing guide](docs/testing.md).
- **Git & Documentation**: Stage explicit files only; keep builds, logs, assets, private tools, and SQLite databases outside Git. When behavior, architecture, invariants, scope, setup, or commands change, update `port/md/` (including `## File Index`), `docs/`, and `README.md` in the same task and commit — never leave them stale or deferred. Refer to `python -B tools/linux_inventory.py` and `python tools/port_status.py` for live counts.
