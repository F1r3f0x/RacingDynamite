# Windows sprite publisher module integration

The target is `IGN_WIN.EXE`, SHA-256
`7665e4e736bfd6c90790cedbb27e2de7e98a167374eb77933533c54ef0dc8782`,
preferred image base `0x00400000`. RVA `0x571B0` is VA `0x004571B0`; its
145-byte FPO extent, instructions, ABI, floating behavior and original-only
submission observations are documented in [sprite backend evidence](windows_sprite_backend.md).
The original Windows source filename remains unknown.

The existing publisher and its request, coefficient and active-pointer state now
compile directly from `decomp/src/graphics_sprite.c`, using the same separately
verified GCC x87 options as the differential backend contract. The shared
validation DLL links that production owner to the reconstructed
`Gfx_SubmitSpriteRequest` and rasterizer, replacing the former draw trap in
that DLL. Other focused fixtures retain their explicit boundaries. The shared
call audit now requires the publisher's direct call to the submission routine.

A fresh read-only Ghidra query found no defined function at `0x004571B0`,
consistent with the existing FPO and instruction evidence. Its xref query for
submission VA `0x00457370` reports the unconditional call at `0x00457232`.
The backend differential and shared initialization, submission, memory lifecycle
and dispatch diagnostics passed; these have modeled boundaries and are not a
native game acceptance. x87 exception/status flags and unmasked traps remain
outside the backend contract. Real executable startup, OS input, interactive
menus, presentation, audio/music and representative races remain unproven;
DEV-016 and DEV-017 remain open.

The workflow parser previously attributed an unchanged first legacy function's
whole file preamble to that function after moving its predecessor. The gate now
accepts only an exact retained preamble and unchanged annotation suffix, and
still rejects a removed identifier referenced by any surviving body. Regression
tests cover both cases; actual body and provenance changes remain gated.
