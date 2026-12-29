# Build and Testing (`port/CMakeLists.txt`, `port/configure_ninja.py`, `port/tests/`)

## Intent

Keep builds reproducible, warning-clean, and storage-safe across Clang, GCC, Sanitizers, hardware x87, and software `SoftExt80`.

## Design Decisions

- **Dual build files**: Keep `port/CMakeLists.txt` and `port/configure_ninja.py` in sync for all libraries, sources, tests, and `RD_EXT80_UNITS` / `EXT80_UNITS`.
- **Third-party headers**: Include `port/third_party/` with `-isystem` so project warnings (`-Wall -Wextra -Wpedantic`) stay strict without external noise.
- **Storage ceiling guard**: Wrap builds, tests, and isolated runs with `python ../run-build-scratch.py [--private-wine] -- <cmd>` from `RacingDynamite-port/`. It stops runs at 295 GB (5 GB below the 300 GB workspace ceiling) and cleans `$RACING_BUILD_SCRATCH` after foreground exit.
- **Four test layers**:
  1. Native CTest suite (`port/tests/test_*.cpp`) across 4 configs (`clang-rel-hw`, `clang-rel-soft`, `clang-san-soft`, `gcc-rel-soft`).
  2. 200 Python differential and live replay scripts (`port/tests/replay_*.py`) run with `uv run --frozen python -B`.
  3. Static zero-x87 audit on `librd_core.a` when `SoftExt80` is enabled.
  4. `.githooks/pre-commit` (`tools/workflow.py check --staged`) for `decomp/` qualification.

- Build `rd_assets_core` and `rd_assets_tests` with libpng and nlohmann_json. Run the tests without SDL or a display. Keep pack fixtures in the test scratch directory.

## Tricky Aspects

- Run the three GL tests with the system video driver. Use exit code 77 when the required display or assets are unavailable. For release checks use `-DRD_REQUIRE_GL_TESTS=ON` with SDL3. A skipped GL test must fail this check. The UI suite still runs fallback graphics without retail assets and reports the missing retail coverage as a skip. Keep leak detection enabled on the X11 sanitizer run.
- Get the target from the compiler for the standalone Ninja build. Select software arithmetic on non-x86 targets and compile the required adapters as C++.

- When `SoftExt80` compiles the 19 generated `.c` units as C++20, pass `-idirafter decomp/include` so `decomp/include/stdint.h` does not shadow system C++ headers. Also pass GCC C++20 compatibility defines (`_Static_assert`, `_Alignas`, `_Thread_local`).
- `run-build-scratch.py` is a periodic launcher guard, not an OS or Btrfs kernel quota. Keep build commands in the foreground so scratch cleanup runs reliably.

## References

- [Testing guide](../../../docs/testing.md)
- [SoftExt80 build and audit](../../../docs/soft_ext80.md)
- [Oracle workflow](../../../docs/workflow.md)
