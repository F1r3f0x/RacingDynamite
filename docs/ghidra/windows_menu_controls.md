# Windows menu controls and preview caller

## Identity and placement

The source is standard Windows `IGN_WIN.EXE`, 915968 bytes, SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`,
PE32/x86 image base `0x00400000`. RVA `0x10D80` is VA `0x00410D80`;
its 1940-byte FPO extent has SHA256
`7adc62baa5eed800a9ea72d0f8c907879859e02c70482d7173962446ea3c5ee4`
and FPO tuple `(1940,67,0,5136)`. It is a cdecl void function with no
arguments. Caller RVA `0x109D0` invokes it during preview update steps when
view distance is nonpositive. Original translation-unit names are unknown.

Analysis used the local Ghidra headless/stdio working copy, authentic target
identity check, FPO records, bounded disassembly and original execution. Local
analysis records include `build/workflow/resume-20261102-controls-ghidra-identity.json`,
`resume-20261102-menu-preview-ghidra.json`,
`resume-20261102-menu-control-disassembly.json` and its `-tail.json` sibling.
The original project and executable were not modified. DOS evidence is not used.

The production owner is `decomp/src/menu.c`. It reuses the existing packed
24-byte page, 28-byte item and 22-byte editor views, the sole `MenuPageRuntime`,
selection history, active-key pointer, previous selection and editor-mode words.
The writable84-byte scan-to-text table at VA `0x004932C8` is initialized from
original bytes; it is separate from the existing default action table.

## Recovered behavior

The handler consumes256 scan flags in ascending order. Each active flag may
invoke the page callback after saving preview state. Return `0x441` consumes
that event without further processing. Page callback arguments are bytes;
original callback VA `0x00409610` reads the action byte at VA `0x0040971D`.
The high24 bits left in the original argument slot are not a DWORD parameter.
Item callbacks receive the original DWORD argument and sign-extended action.
Callback-induced changes to page/item/selection state are observed in the
original order.

Actions±1 wrap selection; ±2 clamp and restore the prior selection if every
item tried is disabled. Actions±3 wrap numeric values, ±4 clamp, and ±5 assign
an endpoint. Confirm/cancel actions enter or leave editors and call the real
page transition. Editing preserves the original uppercase scan table,
backspace behavior, length clamp, accepted-key mask and immediate return after
key capture. Confirmation copies the null-terminated buffer by DWORDs and
remaining bytes. Copies are unbounded, as in the executable.

Changes to selection refresh both old and new widget handles. Numeric changes
refresh the secondary handle. These calls execute the existing real refresh,
transition, state-save and flag-consumer bodies, rather than replacement menu
interfaces. The shared and focused link builders no longer supply a fake
`Menu_ProcessControls` body. Existing isolated preview tests explicitly intercept the
new symbol; the dedicated controls contract executes it and its real caller.

## Preserved incoming-stack cache

The original leaves the numeric cache at entryESP minus `0x104` uninitialized
when the old item has no numeric value. A callback or navigation that reaches
a numeric item then compares against that incoming word. Its value can suppress
an otherwise extra refresh. Initializing it to zero changes observable behavior.

The earlier compiler-frame access and seeded comparisons described here were
historical reconstruction evidence. VC4.2 does not implement the GNU builtin
used by that draft. Current production uses the evidenced minimal frame/LEA
assembly exception documented in windows_menu_control_cache_matching.md, with
fresh complete-object emulation. Native private-frame equivalence remains open.
This does **not** establish equivalence of complete private frames, arbitrary
callbacks inspecting the stack, or native caller stack histories. Those limits
must remain explicit before whole-game acceptance.

## Validation contract and limits

`uv run python tools/verify_menu_controls.py` compiles the entire production
menu module using the existing strict C89 builder. It checks the target/routine
fingerprints, FPO extent and original text-map bytes. The contract covers the
action/editor matrix, skip callbacks, limits, masks, callback mutations,
selection bounds, real sprite refresh and page transitions, multiple pressed
keys, repeated incoming-cache state and invalid-pointer faults. It compares
public reads/writes, state, callbacks and preserved registers/stack return for
the control entry. Synthetic user callbacks and Gfx handle dispatch are explicit
boundaries.

The focused contract passes1284 control pairs,3 repeated same-stack calls,
9 invalid-pointer fault pairs and80 caller pairs. The retained focused result is
`build/workflow/resume-20261102-controls-contract2.log`; workflow completion
records immutable compilation/emulation results for RVAs10D80 and109D0.

The actual preview caller, time getter, controls and audio poll execute together.
Caller checks compare state, calls and ABI; the existing caller has different
public instruction access order and is not claimed instruction-identical.
Caller fixtures begin with numeric items and initialize x87 control explicitly.
A retained exploratory run with unspecified fresh Unicorn FPU state produced
precision-dependent differences; explicit control-word cases remain in the
contract. No assertion or original run was removed to conceal that observation.

This is component differential emulation, not native interactive menus.
Configuration RVA `0x4A60`, live callback `0x9610`, frame parent `0x9FB0`,
background/widget parent `0xB820` and model/scene preparation remain integration
work. DEV-016 and whole-game startup, presentation, input, audio/music and races
remain open. No playable executable, instruction match or new native acceptance
is claimed.

## Preview behavioral C review

The complete `Menu_UpdateVehiclePreview` C body now has an independent
[behavioral review](../ports/menu-vehicle-update.md). It captures selected item
before clock, captures live binary64 time before publishing indices, preserves
the signed low word of locked CRT conversion and the inclusive step loop,
drains distance by 25, and retains exit/poll/snapshot/callback ordering.
Both actual native Tick CALLs and the first caller's minus-one branch/distance
transition are exercised. This accepts neither the Tick parent nor the hybrid
controls parent/incoming-cache implementation.

The [page-key review](../ports/menu-page-key.md) separately exercises the complete
current controls callback consumer. It avoids paths consuming its private
uninitialized cache, so the cache limitations above remain. Existing focused
matrices remain historical evidence. Later whole-game observations are listed
in [game smoke](../game_smoke.md), separately from these function contracts.
