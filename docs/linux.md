> Historical reference: the active workflow is now [byte matching](workflow.md). Old behavioral completion commands and port instructions below are superseded.

# Working on the Windows decomp from Linux

Linux is a development host. `decomp/` still reconstructs the authentic
`Ignition/Ignition/IGN_WIN.EXE` as C89/x86 Windows PE32. CMake builds the separate
C11/SDL2 port and is not the decomp build command.

## Fullscreen validation on this Wayland laptop

The serial run `9cce5f8f109f4b31a0bb3f5a943ddb27` passed BltFast and the
windowed surface checks, then failed the unchanged fullscreen frame contract.
A disposable diagnostic observed the original constructor returning success but
providing a2560x1440 backbuffer for its640x480 request in the default prefix.
Software OpenGL removed EGL warnings but did not correct that size mismatch.
The same unmodified probe then passed both original and rebuilt640x480x8 paths,
eight flips and all primary pixels in the existing virtual-desktop prefix with
software OpenGL. These are host observations, not a game-source change or
Windows95 certification. Original failed runs and artifacts remain intact.

For the next complete renewal on this laptop:

```bash
source ../retomar.sh
export WINEPREFIX="$(realpath ../runtime/wine-validation-desktop)"
export LIBGL_ALWAYS_SOFTWARE=1
uv run python tools/workflow.py complete --rva 0x66150 --rva 0x58e00 --full --workers 1
```

The prefix is the existing test-owned1024x768 Wine virtual desktop; the probe
still requests and verifies640x480x8 through the actual SDK. Software renderer
selection is included in validation configuration and freshness checks. No
assertions, cases, required native contracts or timeouts are relaxed. A passing
individual retry does not certify the complete suite; all normal gates remain
required. The runtime diagnostics are under
`build/runtime/present-stage-diagnostic` and
`build/runtime/present-virtual-desktop-diagnostic`.

## Native audio observation on Wine

The old output, voice and loaded-audio hosts repeatedly suspended owned threads
to sample their contexts. Some runs stalled during this observation before
reaching their assertions; a basic context smoke test alone did not reproduce
the stall. The precise Wine/kernel cause has not been established.
The loaded-audio host now enters through a real continuable RaiseException
context and captures return through the unmodified NTDLL DbgBreakPoint export.
The output, voice, DirectSound-initialization and dependent stream hosts use the
same SDK boundaries with two owned events to transfer actual contexts, retaining
their existing multi-phase calls and fault handling. Full serial run
`4c196f776295476a8396c5c7a3e2d6c7` passed39 contracts, including the new bank
lifetime check, then reached the old DirectSound host's120-second timeout.
The rendezvous was extended to those remaining dependent hosts after that
terminal failure. No original or rebuilt instruction is patched. The breakpoint export
must have the verified CC/C3 entry; unsupported hosts fail explicitly.

Output and voice frames sit64KiB below the initial exception frame in an owned
thread with128KiB committed stack, avoiding the live observer's wait stack.
Every original case, entry watch, child counter, full RAM/state comparison,
fault identity and stack/register/CW/x87/MXCSR assertion remains required.
Thread/context event waits remain bounded; subprocess timeouts are unchanged.
Disposable diagnostics passed1,000 cdecl contexts and rejected a stdcall root
and a root whose hardware watch was removed. The output diagnostic passed all
1,262 cases/224 faults; voice passed341 cases/29 faults and1,357 observed entries.
These are component observations, not device audibility or playable-game proof.

The four-worker retry `6a296524166449c3855733f48def4eec` passed46 contracts
before the palette SDK host's45-second timeout; it also exposed the old
attribute-line observer's180-second timeout. The palette host calls SDK routines
directly and has no suspension observer; it passed in the earlier serial run.
The remaining18 Lisa/menu-command/race-chain hosts sharing suspension polling
now use the same bounded event/context helper. Each explicitly retains its old
CONTEXT flag mask, including whether extended registers and debug registers were
requested. Original private junction stops, hardware watches, ABI/FP checks,
fault checks, cases and subprocess timeouts remain required. The original and
rebuilt production modules are unchanged. A final complete serial run is required;
the parallel failure is not promoted into a certificate.

Wine's process-handle counter also reports zero with a live directory search.
The bank contract now observes the real findfirst entry and returned identity,
requires zero closes on loader failure, verifies the search remains live, then
verifies it is invalid after fixture cleanup. Two independent real searches
calibrate the additional process-handle budget. See
[bank evidence](ghidra/windows_audio_banks_native.md). Original leaks remain in
production; all failed immutable runs are preserved.

## Completed component validation checkpoint

Full serial renewal `689c21b879d44363a3bf6e5eeeadeb90` passed all126 contracts
under the virtual-desktop/software environment above. Normal workflow completion
also passed the authoritative fidelity audit, export generation and export check.
Snapshot:
`bdb7b2708c1c3923f65f1d3722565b587fd14adc35dfb965f95a20a3f81512aa`.
The guard suite passed76 tests. No contract identity, RVA coverage, required
evidence, existing case, assertion or subprocess timeout was removed to obtain
the renewal. The two compiler-generated idle-loop shape checks now verify the
actual unmodified SDK CC/C3 capture boundary instead.

The accepted inventory remains494 reconstructed/585 pending of1079 incomplete
candidates:494 current compilation proofs,494 differential-emulation proofs and
161 bounded native proofs. Raw-byte, instruction and linked matches remain zero.
This establishes the Linux component validation workflow for this snapshot;
it does not establish a reconstructed playable executable, original compiler,
Win95 parity, authentic startup/interactive menus or representative races.

The detailed mutable continuation is
`build/workflow/native-validation-isolated-continuation.json`; immutable reports
and the complete manifest are in `build/workflow/runs/689c21b879d44363a3bf6e5eeeadeb90`.
Primary audio observation roots are RVA66150,58E00,67920 and678B0; the complete
manifest binds the Lisa/menu/race dependency coverage. Production game sources
and protected originals/assets were not changed by this validation increment.

Pending lookup/menu-resource/CRT/settings reconstruction is protected in Git stash
`eb2f8dd565d82eaa3fae75dc14067646aece0467`, with an additional database copy at
`build/workflow/pending-reconstruction-499.db`. Its499-function working inventory
is not this accepted494-function snapshot. On resume, recover the lookup/cache
increment at RVA48620 from that stash, reconcile its tracking and new shared-host
dependencies with the renewed database, and finish its own normal gates/commit.
Do not overwrite the renewed database/exports with the older stashed database.
Then resume CA60 and the documented2C00/172B0 queue. Existing focused evidence and
failed immutable runs are preserved; those increments do not need reanalysis
from scratch. The user requested a pause after the next valid commit.

## Environment

Required tools: Python 3.13+, uv, native Clang/LLD (`clang`, `lld-link`,
`llvm-dlltool`, `llvm-nm`), Wine with PE32 support, and w64devkit with its
32-bit GCC backend. Desktop probes also require a working graphical session.
The tracked hooks require PowerShell 7 (`pwsh`). No package-manager changes are
made by the activation scripts.

From the decomp checkout, use Bash:

```bash
source tools/activate-linux.sh
uv sync --locked
uv run python tools/decomp_doctor.py
```

Or Fish:

```fish
source tools/activate-linux.fish
uv sync --locked
uv run python tools/decomp_doctor.py
```

Both scripts find this checkout dynamically and use its own `.venv`. By default
`RACING_GCC_EXE` points to `../toolchain/w64devkit/bin/gcc.exe` and `WINEPREFIX`
to `../runtime/wine-toolchain`. Override those variables **before** activation
when using another installation. `WINEARCH` defaults to `win64` (with Wine's
32-bit execution support). Existing variable overrides are preserved.

`tools/linux-bin/gcc` runs that Windows GCC through Wine, translates absolute
include/source/output paths with `winepath`, and defines `_USE_32BIT_TIME_T`.
This preserves the harness's Win32 `_finddata_t` timestamp/name layout. Using
Linux `/usr/bin/gcc` would produce ELF objects and use the wrong SDK/ABI.
Clang and LLD remain native Linux tools. Python analysis dependencies are locked;
`pymem` is installed only on Windows.

For this prepared laptop, source `../retomar.sh` or `../retomar.fish` to select
w64devkit x64 2.9.1, matching the transferred compiler support files. The local
launchers also set `RACING_WINDOWS_PYTHON` to the isolated Windows Python used
only to query authentic Windows file attributes under Wine; the supervisor
still runs with Linux Python. `RACING_WINDOWS_PYTHON` and its executable/runtime
hashes are included in validation configuration. See `../RETOMAR.txt` for the
separate graphical prefix and the current native-validation blockers.

## Ghidra

This laptop uses Ghidra 12.2 with the locally compiled GhidraMCP 2.0 extension.
The working project is `../ghidra-work/projects/RacingDynamite.gpr` together with
its `.rep` directory. Preserve the recovered original in `../proyecto-pc/`.

From the active `RacingDynamite-decomp` checkout, query it with:

```bash
../toolchain/GhidraMCP-2.0/.venv/bin/python ../ghidra-work/mcp-call.py get_program_info
```

This starts `../ghidra-mcp-local.sh` on demand, opens the existing `IGN_WIN.EXE`
without auto-analysis, and verifies identity through MCP. The backend uses an
ephemeral loopback-only port; the client transport is stdio. No server autostart,
firewall change or native agent-app tool registration is configured. The local
Python MCP client is the verified agent access path. Compatible clients can use
`../ghidra-work/mcp-client-config.json`.

The default launcher discards changes on exit. For an intentionally persistent
analysis session, configure its arguments as `["--save"]`; this saves only in the
working copy. `../ghidra-racingdynamite.sh` opens the GUI on that same copy.
Do not run GUI and headless sessions on it simultaneously: Ghidra takes an
exclusive project lock. The legacy doctor's `--probe-ghidra` localhost:8080 check
does not test this headless/stdio setup; use `get_program_info` above instead.
See `../ghidra-work/MCP-USO.txt` for local launcher details.

## Build and verification

```bash
uv run python tools/build_decomp.py
uv run python -m unittest discover -s tests -p 'test_validation*.py'
uv run python tools/verify_matching.py --full --workers 1
uv run python tools/verify_fidelity.py
uv run python tools/db.py update
uv run python tools/db.py update --check
```

The builder produces a focused validation DLL, not a playable game. The complete
verifier owns contract reports and SQLite results; individual probe scripts only
record results when their existing explicit recording option is used. Keep the
usual preflight, module ownership, hook and staged-check requirements in
[workflow.md](workflow.md). Infrastructure changes have no invented routine RVAs.

Windows probes are invoked explicitly through Wine on Linux. Their existing
assertions, exit-code checks and timeouts remain in force. Native result details
include `execution_host: linux-wine`; these are Wine observations, not native
Windows certification. DirectDraw, DirectInput, audio devices, fullscreen modes
and keyboard focus may fail prerequisites or behave differently under Wine.
Failures must be investigated and reported; they are not skipped or converted to
passes. A doctor pass certifies target inspection only.

Resource exclusions use `flock` on Linux and byte-range locks on Windows. Worker
ready/go handshakes verify dedicated Linux session leaders; group cleanup kills
remaining ordinary descendants after success or failure. RSS sampling covers the
owner and owned process groups. Detached Wine services are outside that scope.
Compiler headers, support binaries, adapters, Wine launchers, host identity and
relevant Wine/display environment are included in configuration provenance.
The mutable Wine prefix, drivers and desktop are not fully fingerprinted, so
native contracts continue to require fresh execution under the existing policy.
Do not reuse another machine's build artifacts as fresh evidence.

Original binaries/assets remain untouched; runtime experiments use copies under
`build/runtime/`. Keep Wine runtime files, `.venv`, build products and logs out of
Git. Ghidra analysis still uses the authentic Windows executable and its verified
Windows VA/RVA provenance.

## Validation on 2026-10-30

On this workspace's Linux host, the PE32 DLL compiles and links successfully.
The 100 focused infrastructure tests pass (39 validation, 44 contract,
13 staged-receipt and 4 probe-process tests). The texture-producer differential
probe passes emulation and Wine execution, including 60 native span pairs and
72 producer pairs. These probe runs were diagnostic and did not promote SQLite
routine statuses or record new fidelity results.

Full certification is blocked in `verify_matching.verify`: the current toolchain
produces 1092 direct helper calls while the existing ordered-call contract expects
1095. A clean checkout of the original `e23b3b2` reproduces the same assertion
with the same toolchain. The contract remains unchanged; the missing calls need
compiler/code-generation analysis before a new full-suite proof can be issued.
The broader Python test collection also retains failures in legacy menu/timer/
verification tests and the staged-hook fixture, reproduced on the original tree.

`verify_fidelity.py`, `db.py update` and `db.py update --check` were attempted.
The complete-contract proof is stale after these infrastructure/registry changes,
so the fidelity/export gate refuses completion. No new progress snapshot or
completion commit is claimed. Existing generated dashboards remain historical
snapshots. There are no reconstructed routine changes or affected RVAs in this
host-infrastructure feature.

## Laptop validation status (2026-10-30)

The setup diagnostics produced 75 passing contracts, 8 failed or blocked
contracts, and 43 unexecuted contracts out of 126. These are accumulated
diagnostic results, not a passing full-suite certificate. Audio and Lisa native
probes encountered suspended-thread context waits under Wine 11.20 WoW64. The
audio-bank probe failed its original-side expected handle-leak check. The HUD
and sample-loader contracts passed after host integration fixes; timed input
passed on its isolated retry. No game implementation or contract assertion was
changed to obtain these results.

Focused checks passed: 39 validation tests, 3 SDK-path tests, 3 Windows VFS tests,
and 2 real Windows file-attribute tests. The broad unit run had 210 passes,
17 errors, 1 failure and 2 skips in 230 tests, including obsolete test APIs and
incomplete historical fixtures. Fidelity audit, export and export check remain
blocked by historical manifest/input freshness. Preserve the transferred PC
evidence; do not promote partial laptop diagnostics to authoritative proof.
The local detailed report is `../checks/full-validation-20261030/result.json`.
