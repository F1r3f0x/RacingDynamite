# Enhanced asset packs

## Intent

Load optional artwork for Enhanced Edition. Keep the game file system, simulation, saves and indexed images unchanged. Do not open packs in Play Original.

## Rules

- Read packs in the application and profile `packs/` directories. Use the IDs in `enhanced.json` (`enabled_packs`) in list order. An empty list disables installed packs. A profile pack takes precedence over an application pack with the same ID.
- Apply each `--pack DIR` after the installed packs, in command order. Do not save this option.
- Check the schema, ID, file paths, file sizes and PNG dimensions before use. Read only regular files inside a pack. Do not follow symbolic links in a pack.
- For each asset, use the last valid replacement. If a file fails a check, report the problem and try the previous pack. Use retail artwork if no replacement works.
- Phase 1 supports `ui.logo`. Keep its logical size of 173 by 57. Draw it at display resolution in the Enhanced game menu. Keep its position, layer order and transitions. Use the original image in the software view.
- Keep the pack reader free of SDL and OpenGL. Test it with generated images and temporary packs. Test the graphics path with and without a replacement.

## Phase 3 menu artwork

- Support the logo, 12 flags, 11 car banners, 7 track cards, the car selection frame, 12 lobby car images and 2 credit logos. Select each image by its retail index. Use the car ID after mapping the selected slot. Use the preview slot during a change. Hide the card when the scale is zero.
- Keep the position, origin, rotation, scale, clipping, draw order and transition of each image. Show replacement images together. Keep the original sprite when its replacement is absent. Keep the original images in Original Graphics.
- A replacement car banner includes the four stat labels. Do not draw a second set of labels on it. Keep the HD labels for retail banners.
- Limit total decoded image memory. Report an invalid replacement and keep the previous valid image.
- Export the supported retail images and a matching manifest to a new directory with `racing_dynamite_tools --export-assets DIR`. Use the menu palette and the source rectangles from the game. Keep index zero transparent for these sprites. Do not start the editor, open a profile or overwrite existing work. Keep generated art outside Git.

## Reference

See the [asset pack architecture](../../../docs/asset_pack_architecture.md) for the file format and later phases.
