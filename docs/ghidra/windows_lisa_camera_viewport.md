# Windows camera viewport projection

## Reviewed Windows behavior

The [VC4.2 C owner](../../decomp/src/lisa3d.c) converts the horizontal scale
before reading the camera pointer. Changing the pointer at the first
conversion redirects all five stores. Changing it at the second leaves them
on the first camera. The vertical scale uses two successive multiplications.
Combining them in the first trial changed the low result by 256 for height
−2147483648 under 24-bit precision with downward rounding.

The [original and candidate comparison](../../tests/race_viewport/camera.py)
checks the pointer read, conversion and store order, five field results,
return value, x87 control and live values. It covers masked rounding modes,
selected aliases and partial faults. The [native caller](../../tests/race_viewport/caller.c)
uses the [scene initializer](windows_race_graphics_scene.md#4-reviewed-windows-behavior)
with a 320×200 view. See the [review](../../tracking/behavior/0x471e0.json)
for exclusions. This check does not describe unmasked traps, arbitrary
stack corruption or all possible dimensions.

## Historical reconstruction

The older compiler and coverage notes below describe earlier snapshots.

Target: `Ignition/Ignition/IGN_WIN.EXE`, SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`,
preferred base VA `0x00400000`. Ghidra's authentic active program is the
user-provided operating assumption; no automated identity endpoint is claimed.
Local PE instructions, FPO, constants and routine hashes are independent evidence.

`Lisa_SetCameraViewport`: RVA `0x471E0`, VA `0x004471E0`, 146 bytes, SHA256
`e21c4343e88b343bec26c892f342097c930927e2b0e859dee2597d8d75fff1fe`.
FPO tuple is `(146,1,2,282)`. The body ends in RET at VA447271; padding is
excluded. The reconstruction name follows the operation and Ghidra label, not
a recovered original translation-unit filename.

Two signed DWORD stack arguments are loaded by FILD before any camera access:
width at entry ESP+4 and height at ESP+8. The caller removes eight argument bytes.
ESI is saved, four local stack bytes are reserved, and EAX is explicitly zeroed
before return. Ghidra's `void` argument list / unsigned64 return are incorrect
for this body: the last converter's incidental EDX is not a public64-bit result.
Ghidra xrefs and local decoding find call VA43E5A9 inside the still unreconstructed
scene/graphics initializer at RVA3E2A0. It pushes game height and full or halved
game width, then discards eight bytes. This caller is not validated by the helper.

## State and arithmetic

The routine reads camera pointer VA63C5F0 once, after the first conversion, and
retains that pointer for all five stores. It writes existing `LisaCamera` fields;
there is no new camera allocation or duplicate storage:

| Offset | Existing field | Retained arithmetic before truncation |
| --- | --- | --- |
| 80 | projection_scale_x | `(width * factor0) * factor1` |
| 84 | projection_scale_y | `(height * factor2) * factor3` |
| 88 | depth_bias | `((width * factor0) + height * factor4) * factor5 * factor6` |
| 9C | screen_center_x | `width * half` |
| A0 | screen_center_y | `height * half` |

Binary64 factors at VAs47ADD0..47AE00 are `0.003125`, `253.0`, `0.005`,
`207.45999999999998`, `0.004166666666666667`, `0.3333333333333333`, `40.0`.
The final half factor at VA47AE08 is binary32 `0.5`. The verifier pins all60
file-backed constant bytes. Volatile constant reads and extended intermediates
retain their input precision and arithmetic order under the caller's x87 PC/RC.
Regrouping or replacing the height factor with rounded `207.46` is unverified.

All five calls target actual CRT converter VA46950C. Its39-byte complete body
has SHA256 `d0a2aca68648a0ae9d5cbfae1b276d4a64d4f797fc0c60f28b64096cdfa3148c`.
It saves CW, ORs in truncation rounding, FISTPs a signed64-bit temporary, restores
CW and returns low/high DWORDs. Only the low DWORD is stored by this caller.
The C89 body uses Lisa's existing `int64_t` compiler extension before narrowing:
a direct signed32 cast changes large-height results. With signed32 dimensions,
all intermediates are finite and the converted values fit signed64. No new
clamp, null check, resolution restriction or overflow repair is introduced.

The existing four-byte-packed168-byte camera layout remains unchanged. Additional
compile-time assertions pin offsets84,88,A0 alongside the existing80/9C checks.
The captured camera is accessed through a volatile view to retain field-store
ordering and pointer-cell aliases. This is a reconstruction ownership choice;
original C qualifiers/source filenames are unknown.

## Actual validation

`uv run tools/verify_lisa_camera.py --record` compiles the **entire** production
`decomp/src/lisa3d.c` with the existing provisional GCC i386/x87 C89 flags and
links real msvcrt imports. There is no extracted implementation, handwritten
assembly, converter stub or success-returning dependency. Shared completion
registers this contract, and the shared DLL exports the real production helper.

The complete original body executes with its actual CRT converter in Unicorn;
the generated C body uses compiler-generated conversions. All twelve masked
x87 combinations (24/53/64-bit arithmetic precision and four rounding modes)
pass3,648 paired calls:

- 3,552 ordinary cases: boundary dimensions including signed32 extremes,
  zero/negative sizes, standard display sizes and200 deterministic random pairs.
- 24 camera-pointer alias cases: the first store overwrites the global camera
  pointer cell, while subsequent stores must keep the captured pointer.
- 60 guard cases and12 null cases:72 expected faults compare exact external
  field-store prefixes and fault addresses, without inventing null success.

Normal calls compare the complete camera bytes, ordered five stores, unchanged
holes, zero return, caller stack/arguments, callee-saved GPRs, restored CW and
empty x87 tag state. Fault checks cover external write prefixes and CW; they do
not equate internal temporary stack layouts or volatile/FPU state at the fault.
The18,072 captured write events include attempted faulting stores.

The native Win32 host separately passes3,552 paired complete original/C calls
over the same ordinary dimensions and twelve PC/RC modes. It HIGHLOW-relocates
the original image to30000000 and reserves the rebuilt DLL's preferred10000000
base, forcing genuine DLL loader relocation. Both execute native x86; no camera
routine or converter instruction is patched or intercepted. Caller-owned camera
buffers are initialized identically and all168 bytes, unchanged holes, zero
return and caller CRT control view are checked after each side. This arithmetic
path needs no original heap/application CRT initialization. Linked msvcrt APIs
are real; other complete Lisa routines are linked but not implicitly validated
by this helper test.

The ignored `build/runtime/lisa_camera_native/native_camera_result.zip` contains
the production DLL, native host, generated case header, import definition,
execution log and command/host manifest. Its hash is the native artifact; the
focused DLL is the compilation/emulation artifact. Results are recorded only
after actual successful execution, not inferred from stage/fidelity labels.

## Limits and next work

The production behavior compiler is provisional GCC16.2 with the existing x87
flags; C89 uses the established64-bit integer extension. This does not identify
the original Windows compiler or certify byte/instruction/linked equality.
Native coverage excludes deliberate faults/aliases, raw CW/GPR/FPSW equality,
nonempty incoming x87 stacks, unmasked exceptions, arbitrary reentry/concurrency
and code/protection-map equivalence. Differential coverage has the explicitly
bounded fault/alias scope above, not every invalid pointer or machine state.

Full scene/graphics initialization at RVA3E2A0, its command-reset/dispatch path,
race loading and complete frame/scene behavior remain separate reconstruction.
Startup, menus, rendering, input, audio and representative races remain open as
whole-game acceptance; this helper and its native contract do not create a
playable rebuilt executable. Existing DEV-008/009 and DEV-010 limitations are
unaffected.
