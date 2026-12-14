# Windows menu page transitions and shared runtime

Source: standard Windows IGN_WIN.EXE (915968 bytes), SHA256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`,
PE32 x86, base VA 0x00400000, entry RVA 0x69950. Local Ghidra identity,
disassembly and PE FPO authenticate RVA 0x11640 / VA 0x00411640, 792 bytes,
FPO `(792,3,1,5133)`, body SHA256
`8c8a0961dcda67d691f9880bb39fb5076931fa254b330033cbc5ce97c4cf86be`.
Original compiler and translation-unit filename remain unknown. The cdecl
argument occupies a DWORD stack slot but only its signed low WORD is consumed;
the return is a 32-bit status. Menu_InitVehiclePreview (RVA 0x10930) and the
unreconstructed control handler (RVA 0x10D80) call this function.

The existing menu owner implements Menu_TransitionPage. A negative direction
at depth zero sets the exit flag and returns zero; positive direction rejects
a disabled selected widget. It saves selection in the page and selection
history, then scans 64-byte route rows of sixteen signed WORD criterion and
destination pairs. Zero criteria are wildcards; other criteria match history
plus one, with wrapping arithmetic. The match limit and history offset are
cached before callbacks. Negative destinations select callbacks at -value-1,
save state and invoke the callback with `(0,-6)` or `(0,6)`. Positive page
destinations select the page table entry and push history. Backward transitions
restore the prior page and optionally its selection. The signed direction is
added without normalization to depth. The accepted key map comes from page+8
or the authenticated 256-byte default at VA 0x004931C8. An editor with mode two
copies its text, including the terminator, into the editor buffer and rescans
its length. Every page item then refreshes both sprite slots through the real
RVA 0x11B40 child. State/count reloads after callbacks are retained.

## Storage and original bugs

`decomp/include/menu_runtime.h` declares the sole packed 882-byte backing
VA 0x004C4FC8..0x004C5339, with compile-time size/offset assertions. All prior
preview, widget, timer, model and settings-control globals within this range
are member aliases, including the 32-byte request at VA 0x004C5110. The separate
68-byte history backing starts at VA 0x004C4E84, four bytes before the existing
sixteen selection words. Previous-page, previous-selection and editor-mode
cells remain separate; renderer-owned view distance is not absorbed.

The original unchecked text copy can overwrite adjacent fields: 264 or more
'A' bytes overwrite selection VA 0x004C50CC with 0x41414141. A forward transition
at depth fifteen writes page_history[16] over the low DWORD of delta time at
VA 0x004C5180. The shared layout preserves both aliases. No bounds checks,
extra history slots, replacement interfaces or invented default state were
added. Overflow outside the authenticated backing is not validated.

RVA 0x11520 now loads both source history words before writing their saved
counterparts, and preserves the original scalar load/store order. The earlier
implementation agreed on final state but not access order. RVA 0x10930 now
calls Crt_New (VA 0x004694B0), clears editor mode, then publishes the allocation;
it previously called raw malloc and published before clearing mode. Its page
call now reaches the reconstructed transition body. The existing CRT policy
retains DEV-015's explicit raw-heap boundary.

## Reviewed preview and route behavior

[Saving preview state](../../tracking/behavior/0x11520.json) reads both
history entries for a level before writing the saved pair. The final
16-bit mode store precedes the previous selection and leaves the adjoining
page-change flag intact. The [comparison](../../tests/menu_routes/contract.py)
checks partial snapshots by stopping on selected memory accesses, including
the first and last history pairs. These are emulator stops, not exceptions
delivered to the application.

[Changing page](../../tracking/behavior/0x11640.json) saves state before a
route callback. A matched callback can run even for direction zero. The
function sends event 6 in that case, reloads the current page and depth,
and refreshes both sprite slots for each item. A change to the selection
during the first refresh does not change the selected bit passed to the
second refresh of that item. The checked cases include both overwrites
described above, redirection during a callback and a missing text terminator
at a page boundary.

The [native initializer](../../tests/menu_routes/caller.c) uses a synthetic
root, a route callback and no visible sprites. It checks the key map, saved
values, callback arguments and exit request. The differential controls
allocation and widget refresh. The tests do not verify widget pixels, all
game routes, arbitrary overflows, or private processor state during faults.

## Historical validation

`uv run python tools/verify_menu_page_transitions.py` compiles the complete
production C89 menu and CRT heap-policy modules. 457 original/C transition
pairs cover forward/backward/zero directions, signed-low-WORD arguments,
disabled widgets, matching/nonmatching routes, null/active callbacks,
remember-selection flags, text lengths 0..268, item counts 0/1/3/8, callback and
graphics mutations, and depths 0/1/2/7/15. They execute real widget and save
children. Another 48 initializer pairs execute the real initializer, timer,
transition, widget, save and allocation-policy bodies, including allocation
success, refusal and retry, with four frame timestamps and four page counts.
Comparisons include complete fixture memory, runtime/history/handle storage,
ordered external reads/writes, callback and graphics arguments, return, stack
balance and preserved registers. Independent state and allocation oracles
supplement differential comparison. The original default-key bytes are checked
against the compiled table.

Graphics dispatch, synthetic route callbacks, raw heap and user new-handler
callback are modeled. This establishes compilation and bounded differential
emulation, not original instruction equivalence, native interactive menus or
whole-game acceptance. Existing native script-player/settings probes bind
legacy field identities to verified offsets in the same production backing.
Their checks remain separate from this transition contract.

Reproducible analysis uses the documented local Ghidra workflow:
`../toolchain/GhidraMCP-2.0/.venv/bin/python ../ghidra-work/mcp-call.py`
with `get_program_info`, `decompile_function_by_address` and
`disassemble_function` at VA 0x00411640, 0x00411520 and 0x00410930. Ignored raw
records are `build/workflow/resume-20261102-page-identity.json`,
`resume-20261102-00411640.json`, `resume-20261102-page-disassembly.json`,
`resume-20261102-menu-save-disassembly.json` and
`resume-20261102-menu-init-disassembly.json`. Production test output is
`resume-20261102-page-production.log`; continuation state is
`build/workflow/resume-20261102-continuation.json`.

Next recover page drawing RVA 0x10AF0 and control handling RVA 0x10D80, then
configuration RVA 0x4A60 and page callbacks RVA 0x9610/0x9FB0. Original-only
control probes show a live uninitialized cached numeric value, including
ordinary navigation on actual player-settings pages; do not silently zero it.
Dispatcher DEV-016, native startup and whole-game acceptance remain unresolved.
