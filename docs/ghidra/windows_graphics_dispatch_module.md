# Windows graphics dispatch module integration

The authoritative image is `IGN_WIN.EXE`, SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`,
preferred image base VA `0x00400000`. Existing routine evidence retains each
FPO extent, ABI and instruction analysis. The original Windows translation
unit name is unknown.

The existing selector, sprite dispatch table/installers and graphics lifecycle
wrappers now live in the directly compiled `decomp/src/graphics_dispatch.c`.
The single owner of sprite pointer words VA `0x0050EBA0..0x0050EBEF` moves with
them. The remaining sprite resources and primitives stay in the extracted
legacy module pending their own migration. Existing surface dispatch and
renderer modules retain their state and ownership.

The moved RVAs are `0x56AF0`, `0x56CA0`, `0x56CB0`, `0x56CC0`, `0x56CF0`,
`0x56D10`, `0x56D20`, `0x56D40`, `0x56D60`, `0x56D80`, `0x56D90`,
`0x56DB0`, `0x56DC0`, `0x56DE0`, `0x56E00`, `0x56E10`, `0x56E30`,
`0x56E40`, `0x56E50`, `0x56E60`, `0x56F20`, `0x56F30`, `0x5C920`,
`0x5C940`, `0x5C960`, `0x61A80`, `0x56BC0`, `0x56BE0`, `0x56BF0`,
`0x56BB0`, `0x56C90`, and `0x56C40`. Their preferred VAs are each RVA plus
`0x00400000`.

A fresh read-only Ghidra call-graph query confirms that the original selector
at VA `0x00456AF0` is called from platform initialization at `0x00412502` and
memory startup at `0x0045B18B`, and calls the surface and sprite installers at
`0x0045B690` and `0x00456E60`. This move removes an extracted-source boundary
on the real startup path; it does not reconstruct the remaining graphics
resources or constitute an executable startup bridge.

Managed diagnostics passed the shared memory suite, graphics entry and sprite
dispatch checks, the full memory lifecycle, file loader, font cleanup/parser
menu-network-state and native HUD checks. The HUD host now compiles the real
dispatch owner alongside its resource fixture; its existing assertions remain.
These are component results with explicit
modeled boundaries, not whole-game acceptance. Normal workflow completion,
fidelity/export audit and the staged gate remain required. Native interactive
menus, OS input, presentation, audio/music and races remain unproven.
