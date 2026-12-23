# Working on Racing Dynamite

## Current State
- **Windows C89 oracle (`decomp/`)**: Complete — all **803/803** reconstructed game functions are pure C compiled with pinned VC4.2 `/TC` and qualified under `behavior-v2`.
- **Native Linux `x86_64` port (`port/`)**: Phases 7 and 8 complete (**803 functions: 498 verified, 254 partial, 51 missing**, zero live-reachable missing; see `docs/linux_inventory.md`). Portable software 80-bit math (`SoftExt80`, see `docs/soft_ext80.md`) is verified on `x86_64` and ready for future ARM64 (Phase 9).

## Rules
- **Windows C89 oracle (`decomp/`, `tracking/`)**: Never alter frozen tracking baselines or weaken verification. Any edit in `decomp/` must preserve calling ABI, struct layout, side effects, and VC4.2 `/TC` qualification under `docs/workflow.md` (`RACING_FORCE_FULL_GATE=1` for full replay). Prune unreferenced scratch proofs with `python tools/port_retention.py --prune`.
- **Native Linux & ARM64 port (`port/`)**: Keep `port/core/` OS-free C++20 (reusing `decomp/src/` via adapters where layouts match), LP64/alignment-safe, and route all 80-bit extended-precision math through `rd/core/math/x87_trig.h` (`rd_ext80_t`, `RD_EXT80`, `rd_x87_*`) so `-DRD_SOFT_EXT80=ON` stays zero-x87.
- **Verification**: Wrap builds and tests with `../run-build-scratch.py`. Verify changes with CTest (`18/18`) and relevant `port/tests/replay_*.py` scripts (see `docs/testing.md`).
- **Git & Documentation**: Stage explicit files only; keep builds, logs, assets, private tools, and SQLite databases outside Git. When behavior, scope, setup, or commands change, update `docs/` and `README.md` in the same commit. Refer to `python -B tools/linux_inventory.py` and `python tools/port_status.py` for live counts.
