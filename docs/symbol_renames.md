# Symbol Rename Remediation

This note records the repo-wide remediation that replaced raw `sub_*`, hex-suffixed partial names, opaque placeholder globals, and redundant VA-suffixed global names across the pure C port of `IGN_WIN.EXE`.

The pre-rename pure C snapshot is tagged as `decomp-c-initial` (`ef20b705ff07969fca9c218df7a6404648429977`).

## Commit Series

| Commit | Summary |
|---|---|
| `cdea4c416b433120bebf8317703fbed20b68a557` | Allow behaviorally reviewed symbol renames via `baseline_symbol` while keeping `tracking/baseline.jsonl` and `tracking/inherited_c.jsonl` frozen. |
| `929e3eb8f72f99f37358c934a379f2c8e5d3b625` | Rename small-owner and `race.c` `sub_*` functions plus `Gfx_UninstalledDispatch_*`, add `tracking/renames.json`, support rename-aware `inherited_credit()`, and pin two VC4.2 `/O2` ordering sensitivities in `decomp/src/race.c`. |
| `ccc63a0492784e63d055afbe67d588c81fddaf79` | Rename remaining `lisa3d.c` `sub_*` functions, `Lisa_EmitPolygon*`, `WorkspaceA/B`, `g_pLisaShadeTable63C5F4`, and three billboard local static keys. |
| `28268c60c1ada97b593e8deb4b1fdb6e68290448` | Rename remaining `sub_*`, CRT (`Crt_FloatingEntry*`), graphics resource, menu, and VA-suffixed globals; fix `g_raceSettingsFilenam` → `g_raceSettingsFilename`; remove 63 stale `#define sub_*` header aliases. |

All 803 reconstructed pure C functions (`355` inherited, `448` behaviorally accepted, `0` remaining) remained qualified through the full staged verification hook at `28268c60c1ada97b593e8deb4b1fdb6e68290448` (receipt `build/port-receipts/e0be4b0de97f014442a613e43908a007880f92df.json`).

## Machine-Readable Mapping & Frozen Baselines

- **[`tracking/renames.json`](../tracking/renames.json)** stores the authoritative bijective rename map (`456` symbol mappings and `8` call aliases).
- **`tracking/baseline.jsonl`**, **`tracking/inherited_c.jsonl`**, **`tracking/import.json`**, and **`decomp/target.json`** remain immutable.
- **`tools/port_behavior.py`** checks `record.get('baseline_symbol', record['symbol']) == baseline[rva]['symbol']` and `record['symbol'] == current[rva]['symbol_name']` so behaviorally reviewed functions can be renamed without altering the frozen baseline.
- **`tools/port_inventory.py`** (`inherited_credit()`) maps tokens back through `tracking/renames.json` before comparing against the frozen `definition_sha256` in `tracking/inherited_c.jsonl`.

## VC4.2 `/O2` Ordering Pins

Renaming identifiers and removing unused header declarations can change VC4.2 hash-table tie-breaking. The following pins preserve exact observable behavior:

- `Race_UpdateCameraSmoothing` (`decomp/src/race.c:986`): explicit parenthesization `((filter_step * response) * delta.value - racer->filtered_b0)` to prevent floating-point reassociation.
- `Race_CaptureImpactParticles` (`decomp/src/race.c:10599`): explicit `double second_y = second->y;` temporary to preserve operand evaluation order.
- `Menu_DrawTransitionWave` (`decomp/src/menu.c:885`): sequence `arc = (cos(arc) * modes[selected].width / height) * progress;` before `arc * factors[5]` so VC4.2 `/O2` emits `fmul [progress]` before `fmul [factors[5]]` in 64-bit (`0x27f`) precision mode.
- `Race_RecalculateStandings` (`decomp/src/race.c:1114`): `race_standings_before_threshold()` sequences `double elapsed = g_raceOrderingElapsedTime;` before `!(elapsed >= g_raceStandingsThreshold)` so VC4.2 `/O2` always loads `_g_raceOrderingElapsedTime` before `_g_raceStandingsThreshold` regardless of header declaration counts.
- `Race_PublishSceneryParticle` (`decomp/src/race.c:3349-3350`): `-(-g_RaceTimer) >= g_raceParticleFarTime` preserves the `g_RaceTimer` then `g_raceParticleFarTime` read order without spilling a `double` (keeping `sub esp, 4` and uninitialized `work` at `ESP - 4`), while keeping the unreferenced `double now;` declaration with `(void)now;` preserves VC4.2's local symbol ID counter so sibling `race.c` COFF bodies do not shift.
- `Race_SpawnTireSmokeParticles` (`decomp/src/race.c:3428-3430`): sequencing `speed *= *(const volatile double *)(racer + 0x118);` before `probability = speed * g_raceSmokeProbabilityScale;` prevents VC4.2 `/O2` from reassociating the three-factor product under `0x27f` (53-bit) precision.

## Notes on Remaining Indexed & Reference Names

- All 60 `g_menuStateSlot01..60` globals and 25 confirmed `g_menuSettingSlot*` macros (plus 28 `MenuPersistentSettings` struct members in `decomp/include/menu_settings.h`) have been promoted to domain names; the bijective `456`-entry baseline mapping in `tracking/renames.json` was updated in place so `inherited_credit()` continues to hash against frozen `tracking/inherited_c.jsonl`.
- The 9 remaining `g_menuSettingSlot*` aliases (`05, 15, 16, 22, 27, 28, 30, 31, 34`) and `unknown_4bf5bc` are write-only serialized defaults in `ign_win.btz` with zero runtime readers in `IGN_WIN.EXE`. Original VAs and byte offsets remain preserved in `decomp/include/menu_settings.h` static assertions.
- `_g_nativeInputGuidA36D02E5` in `decomp/matching.json` embeds a DirectInput GUID suffix, not a virtual address.
- Documentation under `docs/ghidra/`, `docs/ports/`, and `docs/formats/` was bulk-updated to use the canonical names, leaving markdown link targets, generated files, and `docs/legacy_byte_workflow.md` intact. One historical interior label (`sub_0040D2B0` in `docs/ghidra/windows_menu_filter_car_index.md`) is not a tracked function entry and was left unchanged.
