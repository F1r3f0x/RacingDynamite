# Validation outputs and shared resources

This inventory covers the existing core contract and all 102 registered modules.
It records reconstruction validation placement, not recovered original source filenames.

## Ownership rules

- Each worker is a fresh process with an explicit `ValidationContext`, configured before builder/verifier imports.
- BUILD is `build/decomp/windows/runs/<run>/<contract>/`; all objects, DLLs, import libraries, response files and generated link sources inherit it.
- Native runtime directories are `build/runtime/validation/<run>/<contract>/<runtime-name>/`; copied originals/assets, generated hosts/case headers, helper objects/EXEs/libraries, logs, JSON and result ZIPs belong there.
- Worker logs, claims and reports are `build/workflow/runs/<run>/<contract>.*`; existing paths cannot be restarted or overwritten.
- Prewarm outputs are private to `<run>/prewarm`. A complete artifact snapshot is published atomically and consumers copy checked bytes. No worker writes into that snapshot.
- One parent records verification results in SQLite, in the original suite order, after every selected worker and source/configuration guard passes. Workers only collect records.
- The desktop resource uses a user-wide OS byte-range lock owned by the parent for each declared desktop contract. Its supervised child explicitly uses that ownership, avoiding recursive acquisition. Standalone workers acquire their own native-boundary lock. Local resource scheduling avoids occupying worker slots waiting for another local job.
- Other native probes use private processes, address spaces, floating-point state and runtime files. Their C hosts read originals/fixtures from their private current directory. Owned native threads stay inside their probe process.
- Generated temporary sources and binaries are never production modules or committed assets. Durable artifact paths remain available for freshness checks.

## Contract output families

The family below names the directly declared validation DLL, or identifies an imported builder.
Additional shared-builder products use the same private BUILD; runtime products use the runtime owner table.

| Contract | Direct output family | Shared execution resource |
| --- | --- | --- |
| `__main__` | `mem_validation.dll` | private process/files |
| `verify_font_width` | `font_width_validation.dll` | private process/files |
| `verify_font_draw` | `font_draw_validation.dll` | private process/files |
| `verify_sprite_backend` | `sprite_backend_validation.dll` | private process/files |
| `verify_font_cleanup` | `font_cleanup_validation.dll` | private process/files |
| `verify_font_parse` | `font_parse_validation.dll` | private process/files |
| `verify_font_load` | `font_load_validation.dll` | private process/files |
| `verify_mem_free` | `mem_free_validation.dll` | private process/files |
| `verify_mem_alloc` | `mem_alloc_validation.dll` | private process/files |
| `verify_file_helpers` | `file_helpers_validation.dll` | private process/files |
| `verify_file_load` | `file_load_validation.dll` | private process/files |
| `verify_mem_pools` | `mem_pools_validation.dll` | private process/files |
| `verify_mem_destroy` | `mem_destroy_validation.dll` | private process/files |
| `verify_mem_lifecycle` | `mem_lifecycle_validation.dll` | private process/files |
| `verify_sprite_packing` | `sprite_packing_validation.dll` | private process/files |
| `verify_sprite_pixels` | `sprite_pixels_validation.dll` | private process/files |
| `verify_sprite_free` | `sprite_free_validation.dll` | private process/files |
| `verify_gfx_string` | `gfx_string_validation.dll` | private process/files |
| `verify_gfx_table` | `gfx_table_validation.dll` | private process/files |
| `verify_sprite_release` | `sprite_release_validation.dll` | private process/files |
| `verify_sprite_storage` | `sprite_storage_validation.dll` | private process/files |
| `verify_sprite_imageop` | `sprite_imageop_validation.dll` | private process/files |
| `verify_sprite_handleop` | `sprite_handleop_validation.dll` | private process/files |
| `verify_primitive_init` | `primitive_validation.dll` | private process/files |
| `verify_surface_lifecycle` | `surface_lifecycle_validation.dll` | private process/files |
| `verify_surface_open` | `surface_open_validation.dll` | desktop |
| `verify_surface_shutdown` | `surface_shutdown_validation.dll` | desktop |
| `verify_surface_rebuild` | `surface_rebuild_validation.dll` | desktop |
| `verify_graphics_entry` | `graphics_entry_validation.dll` | desktop |
| `verify_input_lifecycle` | `input_lifecycle_validation.dll` | desktop |
| `verify_input_polling` | `input_polling_validation.dll` | desktop |
| `verify_input_cheat` | `input_cheat_validation.dll` | private process/files |
| `verify_input_timed` | `input_timed_validation.dll` | desktop |
| `verify_surface_access` | `surface_access_validation.dll` | desktop |
| `verify_surface_clear` | `surface_clear_validation.dll` | desktop |
| `verify_surface_present` | Imported builder: build_decomp | desktop |
| `verify_surface_palette` | Imported builder: build_decomp | desktop |
| `verify_surface_blit` | `surface_blit_validation.dll` | desktop |
| `verify_surface_copy` | `surface_copy_validation.dll` | desktop |
| `verify_surface_constants` | `surface_constants_validation.dll` | desktop |
| `verify_texture_spans` | `texture_spans_validation.dll` | private process/files |
| `verify_edge_emitters` | `edge_emitters_validation.dll` | private process/files |
| `verify_triangle_slope` | `triangle_slope_validation.dll` | private process/files |
| `verify_edge_clamp` | `edge_clamp_validation.dll` | private process/files |
| `verify_edge_steps` | `edge_steps_validation.dll` | private process/files |
| `verify_edge_splitter` | `edge_splitter_validation.dll` | private process/files |
| `verify_edge_wrappers` | `edge_wrappers_validation.dll` | private process/files |
| `verify_ordinary_edges` | `ordinary_edges_validation.dll` | private process/files |
| `verify_triangle_gradients` | `triangle_gradients_validation.dll` | private process/files |
| `verify_viewport_setters` | `viewport_setters_validation.dll` | private process/files |
| `verify_triangles` | `triangles_validation.dll` | private process/files |
| `verify_sprite_descriptors` | `sprite_descriptors_validation.dll` | private process/files |
| `verify_sprite_dispatch` | `sprite_dispatch_validation.dll` | private process/files |
| `verify_surface_dispatch` | `surface_dispatch_validation.dll` | private process/files |
| `verify_transformed_sprite` | `transformed_sprite_validation.dll` | private process/files |
| `verify_sprite_packet` | `sprite_packet_validation.dll` | private process/files |
| `verify_sprite_submit` | `sprite_submit_validation.dll` | private process/files |
| `verify_sprite_draw_list` | `sprite_draw_list_validation.dll` | private process/files |
| `verify_workspace_a_spans` | `workspace_a_spans_validation.dll` | private process/files |
| `verify_workspace_a_triangles` | `workspace_a_triangles_validation.dll` | private process/files |
| `verify_platform` | `platform_validation.dll` | private process/files |
| `verify_system_resources` | `system_resources_validation.dll` | private process/files |
| `verify_platform_guid_native` | Native runtime helper | desktop |
| `verify_audio` | `audio_validation.dll` | private process/files |
| `verify_audio_sample_loaders` | `audio_sample_validation.dll` | private process/files |
| `verify_joystick` | `joystick_validation.dll` | private process/files |
| `verify_joystick_native` | Imported builder: verify_joystick | private process/files |
| `verify_menu` | `menu_validation.dll` | private process/files |
| `verify_race` | `race_validation.dll` | private process/files |
| `verify_random` | `random_validation.dll` | private process/files |
| `verify_log` | `log_validation.dll` | private process/files |
| `verify_color` | `color_validation.dll` | private process/files |
| `verify_view_distance` | `view_distance_validation.dll` | private process/files |
| `verify_math3d` | `math3d_validation.dll` | private process/files |
| `verify_screenshot` | `screenshot_validation.dll` | private process/files |
| `verify_lisa_lifecycle` | `lisa_lifecycle_validation.dll` | private process/files |
| `verify_lisa_lifecycle_native` | Imported builder: verify_lisa_lifecycle | private process/files |
| `verify_lisa_camera` | `lisa_camera_validation.dll` | private process/files |
| `verify_lisa_clear` | `lisa_clear_validation.dll` | private process/files |
| `verify_lisa_lookup_triangle` | `lisa_lookup_triangle_validation.dll` | private process/files |
| `verify_lisa_points` | `lisa_points_validation.dll` | private process/files |
| `verify_lisa_textured_parents` | `lisa_textured_parents_validation.dll` | private process/files |
| `verify_hud_native` | Native runtime helper | private process/files |
| `verify_lisa_rasterizer` | `lisa_rasterizer_validation.dll` | private process/files |
| `verify_lisa_spans` | `lisa_spans_validation.dll` | private process/files |
| `verify_lisa_spans_native` | Imported builder: verify_lisa_spans | private process/files |
| `verify_lisa_left_edge` | `lisa_left_edge_validation.dll` | private process/files |
| `verify_lisa_left_edge_native` | Imported builder: verify_lisa_left_edge | private process/files |
| `verify_lisa_clipped_left_edge` | `lisa_clipped_left_edge_validation.dll` | private process/files |
| `verify_lisa_packets` | `lisa_packets_validation.dll` | private process/files |
| `verify_lisa_edge_steps` | `lisa_edge_steps_validation.dll` | private process/files |
| `verify_lisa_edge_gradients` | `lisa_edge_gradients_validation.dll` | private process/files |
| `verify_lisa_workspace_builder` | `lisa_workspace_builder_validation.dll` | private process/files |
| `verify_lisa_left_workspace_builder` | `lisa_left_workspace_builder_validation.dll` | private process/files |
| `verify_lisa_clipped_builder` | `lisa_clipped_builder_validation.dll` | private process/files |
| `verify_lisa_clipped_left_builder` | `lisa_clipped_left_builder_validation.dll` | private process/files |
| `verify_lisa_clip_right_edge` | `lisa_clip_right_edge_validation.dll` | private process/files |
| `verify_lisa_clip_left_right_boundary` | `lisa_clip_left_right_boundary_validation.dll` | private process/files |
| `verify_lisa_clip_viewport` | `lisa_clip_viewport_validation.dll` | private process/files |
| `verify_lisa_clip_left_viewport` | `lisa_clip_left_viewport_validation.dll` | private process/files |
| `verify_lisa_composited_spans` | `lisa_composited_spans_validation.dll` | private process/files |
| `verify_lisa_composited_spans_native` | Imported builder: verify_lisa_composited_spans | private process/files |
| `verify_mem_calloc` | Imported builder: build_decomp | private process/files |
| `verify_mem_fatal_oom` | `mem_validation.dll` | private process/files |

## Native runtime owners

The common presentation helper receives a runtime name explicitly from its caller; all such names remain under the caller contract context.

| Path owner module | Runtime name(s) |
| --- | --- |
| `verify_hud_native.py` | `'hud_native'` |
| `verify_joystick_native.py` | `'joystick_native'` |
| `verify_lisa_camera.py` | `'lisa_camera_native'` |
| `verify_lisa_clear.py` | `'lisa_clear_native'` |
| `verify_lisa_composited_spans_native.py` | `'lisa_composited_spans_native'` |
| `verify_lisa_left_edge_native.py` | `'lisa_left_edge_native'` |
| `verify_lisa_lifecycle_native.py` | `'lisa_lifecycle_native'` |
| `verify_lisa_lookup_triangle.py` | `'lisa_lookup_triangle_native'` |
| `verify_lisa_points.py` | `'lisa_points_native'` |
| `verify_lisa_spans_native.py` | `'lisa_spans_native'` |
| `verify_lisa_textured_parents.py` | `'lisa_textured_parents_native'` |
| `verify_native_presentation.py` | `runtime_name` |
| `verify_platform_guid_native.py` | `'platform_guid_native'` |
| `verify_primitive_init.py` | `'primitive_native'` |
| `verify_surface_open.py` | `'surface_native'` |
| `verify_texture_spans.py` | `'texture_spans_native'` |
| `verify_triangle_slope.py` | `'triangle_slope_native'` |
| `verify_triangles.py` | `'triangle_frames_native'` |
| `verify_viewport_setters.py` | `'viewport_setters_native'` |

## Reviewed exceptions and remaining validation

The menu import library formerly hardcoded below the shared build root now uses BUILD.
Platform GUID validation temporarily redirects its imported platform builder to its own runtime/dll directory and restores module globals within that one process.
HUD native fixtures are fingerprinted original picture files, read from Ignition and copied into the private runtime.
The retired runtime_baseline tool is not in this verifier suite and is not used by workers.

The compiler configuration inventory covers actual compiler executables, GCC backend/assembler, adjacent tool DLLs, complete discovered C include trees, pinned analysis-package files, Python binary, target identity and relevant compiler environment.
These identities are checked by the single owner before and after the suite; sharing a sealed descriptor avoids repeating the same global scan in every worker.
The authoritative results reference a hashed configuration artifact. Audits recheck its external inputs, and staged checks attach this artifact alongside the DLL/ZIP outputs.

Real serial/concurrent equivalence, repeated concurrency and peak resource measurement are required before declaring this phase complete.

Supervised workers wait for an ownership handshake before importing contracts or
spawning compiler/native children. The owner attaches their actual Python process
to a Windows job with kill-on-close. It reaps surviving descendants before releasing
the desktop lock, including after worker failure. Analysis import paths are kept
when starting the base interpreter directly, avoiding venv redirector job conflicts.

Resource reports sample the summed working sets of the owner and owned job
processes every 0.25 seconds; shared pages are counted per process. Windows
`PeakJobMemoryUsed` is also reported for each job. These are diagnostic resource
measurements, separate from behavioral evidence.

## Storage lifecycle

New workers use private `build/validation-tmp/<run>/<build|runtime>/<contract>/`
paths. Durable reports refer to immutable objects by hash; successful temporary
outputs are removed only after publication and recording. See
[validation storage](validation_storage.md) for migration and retention.
