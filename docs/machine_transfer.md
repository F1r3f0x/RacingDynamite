# Moving the reconstruction to another machine

The reconstruction goal is paused. This checkpoint preserves the existing
texture-producer/expansion implementation and its required validation/tracking;
it does not declare the game playable. Read AGENTS.md, the local
`.agents/skills/ignition-windows-decomp/SKILL.md`, docs/decomp_plan.md and
docs/windows_playable_roadmap.md before resuming.

## Copy the complete workspace

Copy the entire RacingDynamite directory, including hidden `.git`, the original
`Ignition/` directory and ignored `build/` contents. A Git clone alone omits the
original assets and the immutable validation reports/artifacts required by the
local fidelity auditor. In particular retain all of `build/workflow/runs/`,
`build/runtime/`, `build/decomp/` and configuration/proof files elsewhere in build.
Do not modify or replace original assets during the move.

The authentic standard Windows target remains `Ignition/Ignition/IGN_WIN.EXE`,
915,968 bytes, SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
Exact Windows DEFAULT.PSQ/TEST.PFM were recovered read-only from the matching
bundled game.gog disc; installed DEFAULT2/TEST2 files are different209-frame data.
The exact files have1,124 frames. The extraction tool and fixed source hashes are
in tools/windows_assets.py; materialized copies belong under build/runtime only.

## Validation storage

For migrated evidence, also retain the complete `build/validation-store/`,
including objects, aliases, manifests and pins. See [validation storage](validation_storage.md)
for verified migration, rollback and retention. A Git clone alone is insufficient.

## Reestablish the Windows environment

Use PowerShell, uv-managed Python and32-bit Windows validation tools. Existing
contracts use provisional Clang/LLD and GCC/x87 C89 toolchains plus llvm-dlltool,
PowerShell7 and Windows SDK/runtime libraries. Tools installed outside this
workspace must also be available on the new host. Their observed paths/versions
are recorded by tools/decomp_doctor.py and the per-run configuration manifests;
docs/validation_resources.md describes validation inputs. The original game
compiler remains unidentified; the behavior compiler is not an exact-codegen claim.

From the new project directory:

```powershell
uv run python tools/workflow.py install-hooks
uv run python tools/decomp_doctor.py
uv run python tools/verify_fidelity.py
uv run python tools/db.py update --check
```

On the prepared Linux laptop, Ghidra 12.2 uses the local headless/stdio MCP
launcher and separate `../ghidra-work/projects` working copy; see
[Linux Ghidra setup](linux.md#ghidra). Query `get_program_info` to confirm the
authentic target. Do not assume a server at localhost8080, run GUI and headless
on the same project together, or treat a local install as native agent-tool
registration. The launcher has no autostart and discards changes unless `--save`
is intentionally selected. Read doctor/audit failures rather than overwriting
SQLite or manufacturing replacement passes. A new host/toolchain/path can
invalidate proof configuration; native checks require fresh execution.
Once the environment is ready, normal full renewal is:

```powershell
uv run tools/verify_matching.py --full --workers 4
uv run python tools/verify_fidelity.py
uv run python tools/db.py update
uv run python tools/db.py update --check
```

## Authoritative state and next work

SQLite at database/decomp.db is authoritative. SQL/inventory/function registry
and both HTML dashboards are generated snapshots; do not hand-edit them. The
generated inventory/dashboard snapshot ID and Git log identify this checkpoint.
The local transfer validation handoff is build/workflow/transfer-final-handoff.json.

After this checkpoint's two routines are recorded, the incomplete inventory has
494 reconstructed and585 pending candidates out of1,079, with bounded native
evidence for161 routines. Compilation/emulation, native execution and raw/
instruction/linked matching are separate; the latter three remain zero. See
docs/ghidra/windows_lisa_texture_producer.md for the new scope and limitations.

Next priorities are actual lookup/cache initialization48620 and menu resource
initializerCA60, followed by MenuTick2C00 and Game_StateDispatcher172B0. Existing
WinMain120A0, frame bridge12230 and constructor2970/2980 are reconstructed, but
native whole-game startup and interactive menus are not accepted yet. main.c
has one analyzed tracked dispatcher and otherwise untrusted DOS material; replace
affected code in place under its existing game_state ownership. Reconcile the
platform Game_UpdateFrame name with the actual172B0 dispatcher when migrating it.

The paused run's read-only research and detailed local integration state are in
build/workflow/lisa-texture-next-graph-readonly.json and
build/workflow/integration_takeover_goal_state.json. They supplement the tracked
roadmap; they are not validation results or substitutes for current-state checks.
No automatic continuation is authorized by this transfer note: resume the goal
when ready on the new machine.
