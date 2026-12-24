# Portable Software 80-Bit Extended Precision (`SoftExt80`)

This document describes the portable IEEE-754 binary80 (`SoftExt80`) math subsystem introduced in Phase 7 (`88fb3905`) to eliminate hardware x87 dependencies on extended-precision paths and prepare the native Linux port for future **ARM64 (`aarch64`)** builds.

---

## 1. Why 80-Bit Extended Precision Matters

The original Windows 95 executable (`IGN_WIN.EXE`, compiled with Visual C++ 4.2) runs live gameplay with the x87 FPU control word set to **`0x037f`** (64-bit significand, 15-bit exponent, round-to-nearest-even). Several gameplay and rendering paths rely on intermediate 80-bit values before narrowing to `double` (`binary64`) or truncating to `int32_t`:

- **Vehicle physics & contacts**: vehicle-pair impulse contacts, suspension fallback ground height sums, wall contact edge products and wall angles, drift angles near `2*pi`, recovery easing, and powertrain/transmission calculations.
- **Track & environment geometry**: spline rail inset sums during track loading (e.g., Brazil section 28 lookahead boundary), weather cell origin grids, and chase-camera / object-matrix transforms.
- **Menu & HUD rounding**: race/menu transition wave `cos(asin(norm))` scanline shifts (exact rational boundaries at `320×200 progress=13` and `640×480 progress=5`), turbo gauge rounding, and Time Trial `.GST` ghost centisecond truncation.

On `x86_64`, Linux `long double` and x87 instructions (`fsin`, `fcos`, `fptan`, `fpatan`, `fsqrt`) natively provide 80-bit extended precision. On **`aarch64` (ARM64)**, there is no x87 hardware (`long double` is IEEE `binary128` on Linux or `binary64` on Windows/macOS). `SoftExt80` provides a deterministic, zero-dependency software IEEE-754 binary80 implementation so both `x86_64` and future `ARM64` builds execute the same 80-bit math.

---

## 2. Architecture & Key Files

### 2.1 Core Types & Operations

| File | Role |
| :--- | :--- |
| [`port/core/include/rd/core/math/ext80.hpp`](../port/core/include/rd/core/math/ext80.hpp) | Defines `struct rd::SoftExt80 { uint64_t sig = 0; uint16_t exp_sign = 0; }` with C++20 constructors from `double`/`float`/`long double`/integers/`bool`, implicit `operator double()`, explicit integer/float/`bool` conversions, hidden-friend arithmetic and comparison templates for all arithmetic types, and free compound assignment operators (`+=`, `-=`, `*=`, `/=`) on `(double&, SoftExt80)` and `(float&, SoftExt80)` that preserve x87 promote-operate-store semantics. |
| [`port/core/src/math/ext80.cpp`](../port/core/src/math/ext80.cpp) | Self-contained, zero-dependency IEEE-754 binary80 implementation using `__extension__ using u128 = unsigned __int128;` on 64-bit targets with a portable 64-bit-limb `u128` fallback for 32-bit targets (testable on 64-bit hosts via `-DRD_FORCE_PORTABLE_U128=ON`): **0-ULP** round-to-nearest-even conversions, `add`, `sub`, `mul`, `div`, `sqrt` (exact 128-bit restoring root), `fabs`, `floor`, `ceil`, and IEEE comparisons (including subnormals, infinities, signed zeros, and x87 real indefinite QNaN). |
| [`port/core/include/rd/core/math/x87_trig.h`](../port/core/include/rd/core/math/x87_trig.h) | Unified dispatch header usable from both C11 (`RD_USE_SOFT_EXT80 == 0`) and C++20 (`0` or `1`). Auto-defaults `RD_USE_SOFT_EXT80` to `0` on x86/x86-64 and `1` on ARM/non-x86. Exposes `rd_ext80_t`, `RD_EXT80(x)`, and `rd_x87_{fabs,sqrt,ceil,floor,sin,cos,tan,atan,atan2,asin}`. |
| [`port/tests/test_ext80.cpp`](../port/tests/test_ext80.cpp) | CTest #18 (`rd_ext80_tests`) comparing `SoftExt80` bit-for-bit (all 80 bits via `memcpy`) against hardware x87 `long double` on `x86_64`. |

### 2.2 Transcendental Design (`ext80.cpp`)

All transcendentals (`sin`, `cos`, `tan`, `atan`, `atan2`, `asin`) are evaluated in **`Q3.124` fixed-point** (~60 guard bits past binary80's 64-bit significand):

1. **Range reduction (`reduce_trig_arg`)**:
   - For `|x| <= 1.25`: evaluates the degree-37 Taylor polynomial directly in `Q3.124` without `pi/2` subtraction (matching hardware x87 on `cos(asin(-12/13))` and wave transition frame 12).
   - For `|x| > 1.25`: subtracts `k * kX87PiHalf66` in 192-bit integer arithmetic using Intel's exact 66-bit hardware `pi/2` constant `((0xc90fdaa22168c234ULL << 2) | 3) * 2^-65`, keeping the reduced angle `r` in **unrounded `Q3.124`** (eliminating intermediate 64-bit rounding). This reproduces x87's exact 66-bit reduction signatures (`sin(pi_ld) = -2^-64`, `sin(2*pi_ld) = +2^-63`, `cos(pi_ld/2) = -2^-65`) and the exact drift angle double in `test_phase7_dynamics.cpp`.
2. **Single-rounding tangent (`div_q124_to_ext80`)**: computes `sin(r) / cos(r)` (or `cos(r) / sin(r)` in odd quadrants) via a single 65-bit restoring division directly from `Q3.124`, keeping `max ULP <= 1`.
3. **Factored arcsine (`ext80_asin`)**: evaluates `ext80_atan2(a, ext80_sqrt((1 - |a|) * (1 + |a|)))`, matching both glibc `asinl` and VC4.2 x87 `asin` bit-for-bit on exact rational wave boundaries (`320×200 progress=13` -> `shift == 24` and `640×480 progress=5` -> `shift == 32`).

---

## 3. Migrated Translation Units & Build Integration

### 3.1 Migrated C++ Sources (4 files + 1 adapter header)

- [`port/core/include/rd/core/context.hpp`](../port/core/include/rd/core/context.hpp)
- [`port/core/src/race/ground.cpp`](../port/core/src/race/ground.cpp)
- [`port/core/src/race/recovery.cpp`](../port/core/src/race/recovery.cpp)
- [`port/core/src/race/weather.cpp`](../port/core/src/race/weather.cpp)
- [`port/core/src/race/impact_adapter.h`](../port/core/src/race/impact_adapter.h) (`extern "C"` guard for C++20 compilation)

### 3.2 Migrated Python Code Generators (20 scripts -> 19 `RD_EXT80_UNITS`)

All extended-precision types (`long double`), `*L` float literals, and `sinl`/`cosl`/`tanl`/`atanl`/`atan2l`/`asinl`/`sqrtl`/`fabsl`/`floorl`/`ceill` calls emitted by the following generators were normalized to `rd_ext80_t`, `RD_EXT80(...)`, and `rd_x87_*`:

`obstacle_math.py`, `ghost_capture.py`, `hud_motion.py`, `menu_widgets.py`, `object_matrix.py`, `lisa_raster.py`, `spline_c.py`, `powertrain.py` (inlined by `transmission.py`), `transmission.py`, `suspension.py`, `chase_camera.py`, `hud_layout.py`, `vehicle_pose.py`, `remote_motion.py`, `wave_c.py`, `menu_records.py`, `font_scan.py`, `game_time.py`, `menu_preview.py`, `skid_audio.py`.

### 3.3 Build System Behavior

- **CMake** ([`port/CMakeLists.txt`](../port/CMakeLists.txt)):
  - Always compiles `port/core/src/math/ext80.cpp` and `rd_ext80_tests` so `SoftExt80` is tested on every build.
  - Exposes `-DRD_SOFT_EXT80=ON|OFF` (defaults to `OFF` on x86/x86-64, `ON` elsewhere).
  - When enabled, compiles the 19 `RD_EXT80_UNITS` generated `.c` files as **C++20** with `-DRD_USE_SOFT_EXT80=1`, `-idirafter decomp/include` (preventing `decomp/include/stdint.h` from shadowing system C++ headers), and GCC C++20 compatibility defines (`-D_Static_assert=static_assert -D_Alignas=alignas -D_Thread_local=thread_local`).
- **Ninja** ([`port/configure_ninja.py`](../port/configure_ninja.py)):
  - Exposes `--soft-ext80` applying the same C++20 compilation rules to `EXT80_UNITS`.

---

## 4. Build, Test, and Audit Commands

Run from the workspace root (`RacingDynamiteProject/`):

```sh
# 1. Default x86-64 hardware x87 build + CTest (18/18)
python ./run-build-scratch.py -- bash -lc '
  uvx --offline cmake -S RacingDynamite-port/port -B "$RACING_BUILD_SCRATCH/hw" \
    -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ \
    -DRD_BUILD_SDL3=ON -DRD_SOFT_EXT80=OFF
  uvx --offline cmake --build "$RACING_BUILD_SCRATCH/hw" -j"$(nproc)"
  uvx --offline --from cmake ctest --test-dir "$RACING_BUILD_SCRATCH/hw" --output-on-failure
'

# 2. Pure-software SoftExt80 build + CTest + zero-leak & zero-x87 audits
python ./run-build-scratch.py -- bash -lc '
  uvx --offline cmake -S RacingDynamite-port/port -B "$RACING_BUILD_SCRATCH/soft" \
    -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ \
    -DRD_BUILD_SDL3=ON -DRD_SOFT_EXT80=ON
  uvx --offline cmake --build "$RACING_BUILD_SCRATCH/soft" -j"$(nproc)"
  uvx --offline --from cmake ctest --test-dir "$RACING_BUILD_SCRATCH/soft" --output-on-failure
  ! grep -rnE "\blong\s+double\b|[0-9]L\b|\b(sin|cos|tan|atan|atan2|asin|sqrt|fabs|floor|ceil)l\b" \
    "$RACING_BUILD_SCRATCH/soft"/*.c
  ! objdump -d "$RACING_BUILD_SCRATCH/soft/librd_core.a" | \
    grep -E "\b(fsin|fcos|fptan|fpatan|fsqrt|fldt|fstpt|faddp|fmulp|fdivp|fsubp|fild|fistp)\b"
'

# 3. Ninja sanitizer build with --soft-ext80 (used by port/tests/replay_*.py)
python ./run-build-scratch.py -- bash -lc '
  cd RacingDynamite-port
  python3 port/configure_ninja.py --cxx clang++ --soft-ext80
  ninja -C port/build-san -j"$(nproc)"
'
```

---

## 5. Verified Results & Honest Limits

All logs are retained under `build/live-session/phase7-soft-ext80/`.

### 5.1 Compiler & Sanitizer CTest Matrix (18/18 each)

| Configuration | Compiler | Flags | Result | Time | `rd_ext80_tests` max ULP (64-bit sig) |
| :--- | :--- | :--- | :--- | :--- | :--- |
| `clang-rel-hw` | Clang 23.1.7 | `Release`, `RD_SOFT_EXT80=OFF` | **18 / 18 PASS** | `1.67s` | `0` arith/conv; `sin=1 cos=1 tan=1 atan=1 atan2=1 asin=1` |
| `clang-rel-soft` | Clang 23.1.7 | `Release`, `RD_SOFT_EXT80=ON` | **18 / 18 PASS** | `2.34s` | `0` arith/conv; `sin=1 cos=1 tan=1 atan=1 atan2=1 asin=1` |
| `clang-san-soft` | Clang 23.1.7 | `Debug`, `ASan+UBSan`, `RD_SOFT_EXT80=ON` | **18 / 18 PASS** | `5.99s` | `0` arith/conv; `sin=1 cos=1 tan=1 atan=1 atan2=1 asin=1` |
| `gcc-rel-soft` | GCC | `Release`, `RD_SOFT_EXT80=ON` | **18 / 18 PASS** | `2.53s` | `0` arith/conv; `sin=1 cos=1 tan=1 atan=1 atan2=1 asin=1` |

Note: `test_ext80.cpp` marks the wave boundary reference inputs `volatile` so GCC `-O2` compares against runtime x87/glibc `asinl` rather than MPFR compile-time constant folding.

### 5.2 Audits, Replays & Live Comparisons (`RD_SOFT_EXT80=ON`)

| Check | Result | Details |
| :--- | :--- | :--- |
| Generated `.c` leak audit | **0 matches** | Zero `long double`, `*L` literals, or `*l` math calls across all generated `.c` units. |
| `objdump -d librd_core.a` x87 audit | **0 matches** | Zero `fsin`/`fcos`/`fptan`/`fpatan`/`fsqrt`/`fldt`/`fstpt`/`faddp`/`fmulp`/`fdivp`/`fsubp`/`fild`/`fistp` instructions in `librd_core.a`. |
| Math/race regression replays (`port/build-san --soft-ext80`) | **9 / 9 PASS** | `replay_collision_math` (512+512+129+284+264+240), `replay_walls` (50+480), `replay_road` (all 7 tracks, max angle error `0`), `replay_save_trial` (12), `replay_wave` (324,000 gradient bytes, 141 menu transitions, 306 race wave frames), `replay_recovery` (801+82+80), `replay_weather` (32,340+72+256+252), `replay_single_race`, `replay_awards` (60). |
| Live Windows vs Linux `mode-pursue-CANADA-45sec` (`1,808` frames, `45.052s`) | **Exact match** | `1,378 / 1,378` exact AI decisions, `first_step: null`, `first_position: null` (`largest_position_offset: 7.034e-5`), `camera.first_difference: null`, `pursuit.first_difference: null`. |
| Live Windows vs Linux `mode-pursue-CANADA-results-pixels` (`2,878` frames, `75.029s`) | **`2,534 / 2,878` exact frames** | `first_step: null`, `speedometer.first_difference: null`, `pursuit.first_difference: null`, `finish.first_differences: {}`, `first_position` at frame `1,379` racer 5 (`dist=1.018e-4`), first pixel diff at frame `2,534` (`65.425s`, 56 px), `same_results_page: 105/449`. |

### 5.3 Honest Scope Limits

- **Hardware x87 remains default on `x86_64`**: Because `SoftExt80` transcendentals can differ from AMD/Intel x87 microcode by up to `1` ULP in the 64th significand bit, the 75-second Canada Pursue pixel capture matches `2,534/2,878` exact frames under `RD_SOFT_EXT80=ON` vs `2,878/2,878` under default hardware x87 (`RD_SOFT_EXT80=OFF`).
- **ARM64 toolchain not installed on host**: No `aarch64-linux-gnu-g++` or `qemu-aarch64` is installed on the current development machine, so cross-compilation and QEMU execution remain for Phase 9. Testing `-DRD_SOFT_EXT80=ON` on `x86_64` exercises the identical zero-x87 C++20 codepath.
- **Replay sweep scope**: Under `--soft-ext80`, we ran all 18 CTest binaries, the 9 math/physics/wave/weather/recovery/save/single-race/awards differential replays, and both live Canada Pursue traces, rather than every non-math `replay_*.py` script.
