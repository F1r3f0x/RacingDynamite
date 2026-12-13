# Windows graphics resources module integration

The authoritative image is `IGN_WIN.EXE`, SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`,
with preferred image base VA `0x00400000`. Existing routine evidence retains
the extent, ABI and instruction analysis; the original translation unit names
are unknown.

Thirty existing sprite workspace, allocation, packing, descriptor and primitive
initialization routines now compile directly from `decomp/src/graphics_resources.c`,
along with their existing shared state. Their RVAs are `0x5D840`, `0x5C9F0`,
`0x63AB0`, `0x5F490`, `0x607C0`, `0x5F640`, `0x5FA50`, `0x60B50`,
`0x5E610`, `0x611D0`, `0x614D0`, `0x61690`, `0x5F4A0`, `0x61840`,
`0x5F8B0`, `0x61A60`, `0x617E0`, `0x61870`, `0x616C0`, `0x5C830`,
`0x61360`, `0x5F560`, `0x60480`, `0x618B0`, `0x612A0`, `0x61530`,
`0x61210`, `0x614B0`, `0x612E0`, and `0x5C7F0`. The sine table initializer
at RVA `0x60740` compiles from `decomp/src/graphics_sine.c` with the existing
separate x87 compiler settings; its table remains owned by the resource module.
Preferred VAs equal the RVAs plus `0x00400000`.

A fresh read-only Ghidra call graph confirms that primitive initialization at
VA `0x0045E610` is called from `0x0045B184` and calls the sine initializer at
`0x00460740`, among the other initializers. This migration preserves the existing
implementations and removes their extracted-source build boundary. The native
sprite drawing routine remains in the legacy extraction.

Managed component checks exercise the existing bounded initialization, resource,
HUD and graphics paths; their modeled boundaries remain in effect. Workflow
certification is separate. Native executable startup, interactive menus, OS
input, presentation, audio/music and representative races remain unproven;
DEV-016 and DEV-017 remain open.
