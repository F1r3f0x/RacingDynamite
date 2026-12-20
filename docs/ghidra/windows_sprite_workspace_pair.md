# Sprite workspace initializer at RVA 0x65B94

The authenticated Windows PE contains a complete 33-byte routine between
Vec3d_Add and Gfx_RasterizeSpritePacket. Three INT3 alignment bytes follow
the return of Vec3d_Add. At 0x465B94 PUSHAD saves the general registers,
then the routine loads 4096 into EAX and EBX and calls Gfx_InitSpriteWorkspacePrimary
at 0x45D840. It repeats both loads and calls Gfx_InitSpriteWorkspaceSecondary at
0x45C9F0. POPAD and RET end the routine at 0x465BB5 exclusive, the entry of
the following sprite rasterizer. The complete extent has SHA-256
8328bf715a062fdaa74d1bfeaddc79b694fc44b69158b8f81ec84ce27601ece5.

A read-only Ghidra inspection authenticated the executable before reading
the routine, both callees, and the adjacent functions. Ghidra reports no
incoming reference at 0x465B94. The two direct calls resolve at their own
instruction sites. Both initializers have existing matched implementations
in graphics_resources. The enclosing wrapper belongs with the contiguous
sprite raster code in renderer. Its descriptive name is local to the
reconstruction.

The assembly exception preserves the private register contract, including
the second assignment to each input register and the full general-register
save. The return leaves the second callee's arithmetic flags in place. The
pinned compiler emits the complete wrapper with two ordinary REL32 calls.
