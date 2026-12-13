# Game_StateDispatcher (0x004172B0)

## Provenance and extent

- Target: `Ignition/Ignition/IGN_WIN.EXE`, local SHA-256
  `7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`.
- Ghidra function: `Game_StateDispatcher` at VA `0x004172B0`, RVA `0x172B0`.
- Complete FPO body: 2664 bytes, VA interval `0x004172B0` through
  `0x00417D17` inclusive; FPO record `(2664, 28, 0, 5136)`.
- SHA-256 of the complete locally extracted extent:
  `cede02b6a866b89a80c5459fdda69148eaa8ee5a1fcfc73e5493cd5a614987f2`.
- Ghidra currently displays a zero-argument `undefined4 __stdcall` signature.
  The return-value type and convention are not yet independently established;
  zero parameters make caller/callee stack cleanup uninformative.
- The function lies in the executable `.text` section. This analysis does not
  determine the original compiler or linked-code parity.

## Caller and pause-path evidence

Read-only Ghidra MCP queries against the user-opened program returned:

- `App_FrameTick` at VA `0x00412230` calls the dispatcher at `0x00412284`.
- `WinMain` calls `App_FrameTick`; this connects the dispatcher to the native
  application frame path, but does not prove a rebuilt executable.
- The dispatcher calls `Input_ProcessRaceHotkeys` at `0x00417832` and
  `0x004179E7`.
- It calls `Race_DrawPauseMenu` at `0x00417C1B` and `0x00417C6D`.
- It calls `Race_DrawConfirmDialog` at `0x00417C22`, `0x00417C74` and
  `0x00417C88`.

These call sites are in one FPO-bounded body and agree with the locally
fingerprinted Windows PE. Ghidra reports the pause-renderer xrefs from
`Game_StateDispatcher`; no decompiler output is stored as source evidence.

## State outline

The decompilation and named global references indicate that the dispatcher
coordinates intro handling, menu initialization/ticking, staged track/race
loading, active race updates, pause/confirmation overlays, screen flips and
result/exit transitions. Address-backed state labels already present in the
project's Windows global inventory include:

| Address | Name | Current interpretation |
|---|---|---|
| `0x00639394` | `g_IntroState` | Intro/menu initialization stage |
| `0x00563C3C` | `g_MenuState` | Interactive menu state |
| `0x00563D9C` | `g_MenuSelection` | Processed menu selection state |
| `0x00553290` | `g_RaceLoadStage` | Track/race load stage |
| `0x00525E5C` | `g_InRace` | Active race flag |

The remaining fields, type/layout details, transition invariants and full
dependency/state ownership still need independent recovery. The FPO extent and
Ghidra analysis alone do not establish runtime parity for this body.

## Tracking and verification

The candidate is reconstructed at RVA `0x172B0` in module `game_state`
(`decomp/src/game_state.c`, header `decomp/include/main.h`) with fidelity `ADAPTED` (DEV-016).
Selected modeled transition cases are compared against authentic `IGN_WIN.EXE`
in Unicorn by `tools/verify_platform.py`. Its build compiles the complete production `game_state.c` module and supplies
modeled child boundaries and state fixtures; it does not demonstrate startup,
interactive menus or races. Real dependency integration remains necessary.

## Unresolved stack-dependent branch

At VA `0x0041732F` the Windows body loads `[esp + 0x1c]` when the menu state
is not 1, without first writing that slot on this entry path. With main state
0, menu state 0, selection flag 1 and a modeled successful shutdown, separate
Unicorn sessions seeded the slot with 0, 2 and 3. The authentic body respectively
left selection pending, called load stage 1 and advanced the load stage to 2,
or set the native stage to 2. The C implementation always behaved like the zero
case. The seed is at entry ESP minus `0x64`, after accounting for the `0x70`
local allocation and four register pushes. This is an observed difference on
modeled incoming states; reachability during a real game remains unproven.
The component checks explicitly retain this diagnostic and do not count it as
an equivalent original/C case. `menu_code = 0` must not be treated as a
faithful replacement for that stack-dependent behavior.

Reconstruction workflow:

```bash
uv run python tools/workflow.py preflight --rva 0x172B0 --module game_state --placement-reason "Top-level Windows stage and runtime dispatch owns intro, menu, loading, active race and pause transitions" --file decomp/src/game_state.c --file decomp/include/main.h --file docs/ghidra/windows_game_state_dispatcher.md
uv run python tools/verify_platform.py
uv run python tools/workflow.py complete --rva 0x172b0 --workers 2
```
