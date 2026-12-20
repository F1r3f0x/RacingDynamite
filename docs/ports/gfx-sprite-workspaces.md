# `Gfx_InitSpriteWorkspaces` (`0x65b94`)

`Gfx_InitSpriteWorkspaces` in `decomp/src/renderer.c` is now assembly-free pure C,
calling `Gfx_InitSpriteWorkspacePrimary()` followed by `Gfx_InitSpriteWorkspaceSecondary()`.
This completes pure C conversion of all tracked functions in `decomp/src/renderer.c`.

- Contract: `gfx-sprite-workspaces-v1` (`tests/gfx_sprite_workspaces/run.py`)
- Mutation control: drops `Gfx_InitSpriteWorkspaceSecondary()`
- Evidence: `build/gfx-sprite-workspaces/c3c1e24cfd914b35aa3de05fd060e8b7/result.json`
  (2/2 cases passed, 2/2 mutation detections, native caller exit `0` / negative `86`).
